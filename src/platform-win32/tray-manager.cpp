#include "platform-win32/tray-manager.h"

#include <string>
#include <strsafe.h>

namespace v1_platform_win32 {
    TrayManager::TrayManager(HWND hWnd, PCWSTR windowName) : hWnd(hWnd), windowName(windowName) {}

    TrayManager::~TrayManager() {
        if (trayMenu) {
            DestroyMenu(trayMenu);
        }
        Shell_NotifyIcon(NIM_DELETE, &nid);
    }

    void TrayManager::Initialize() {
        NOTIFYICONDATA nid = {};
        nid.cbSize = sizeof(NOTIFYICONDATA);
        nid.hWnd = hWnd;
        nid.uID = 1;
        nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        nid.uCallbackMessage = WM_USER + 1;
        nid.hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(301));
        StringCchCopy(nid.szTip, ARRAYSIZE(nid.szTip), windowName);
        Shell_NotifyIcon(NIM_ADD, &nid);

        trayMenu = CreatePopupMenu();
        AppendMenu(trayMenu, MF_STRING | (IsApplicationRunningAsAdmin() ? MF_CHECKED : MF_UNCHECKED) | MF_GRAYED, 1001,
                   L"管理员模式");
        AppendMenu(trayMenu, MF_STRING | (IsStartupEnable() ? MF_CHECKED : MF_UNCHECKED), 1002, L"开机启动");
        AppendMenu(trayMenu, MF_STRING | MF_UNCHECKED, 1003, L"全局快捷键");
        AppendMenu(trayMenu, MF_STRING, 1004, L"关于");
        AppendMenu(trayMenu, MF_STRING, 1005, L"退出");
    }

    void TrayManager::HandleMessage(LPARAM lParam) const {
        if (lParam == WM_LBUTTONUP) {
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);
        } else if (lParam == WM_RBUTTONUP) {
            POINT pt;
            GetCursorPos(&pt);
            SetForegroundWindow(hWnd);
            TrackPopupMenu(trayMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
        }
    }

    void TrayManager::HandleItemMessage(WPARAM wParam) {
        switch (LOWORD(wParam)) {
        case 1002: {
            MENUITEMINFO mii{};
            mii.cbSize = sizeof(MENUITEMINFO);
            mii.fMask = MIIM_STATE;
            GetMenuItemInfo(trayMenu, 1002, FALSE, &mii);
            if (mii.fState & MFS_CHECKED) {
                mii.fState = MFS_UNCHECKED;
                SetStartup(false);
            } else {
                mii.fState = MFS_CHECKED;
                SetStartup(true);
            }
            SetMenuItemInfo(trayMenu, 1002, FALSE, &mii);
            break;
        }
        case 1003: {
            MENUITEMINFO mii{};
            mii.cbSize = sizeof(MENUITEMINFO);
            mii.fMask = MIIM_STATE;
            GetMenuItemInfo(trayMenu, 1003, FALSE, &mii);
            if (mii.fState & MFS_CHECKED) {
                mii.fState = MFS_UNCHECKED;
            } else {
                mii.fState = MFS_CHECKED;
            }
            SetMenuItemInfo(trayMenu, 1003, FALSE, &mii);
            break;
        }
        default:;
        }
    }

    bool TrayManager::IsApplicationRunningAsAdmin() {
        BOOL isAdmin = FALSE;
        PSID adminGroup = nullptr;
        SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;

        if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0,
                                     0, 0, &adminGroup)) {
            CheckTokenMembership(nullptr, adminGroup, &isAdmin);
            FreeSid(adminGroup);
        }
        return isAdmin;
    }

    bool TrayManager::IsStartupEnable() {
        HKEY hKey = nullptr;
        LONG result =
            RegOpenKeyEx(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey);
        if (result != ERROR_SUCCESS) {
            return false;
        }

        DWORD dwType = REG_SZ;
        wchar_t regValue[MAX_PATH];
        DWORD size = sizeof(regValue);
        result = RegQueryValueEx(hKey, windowName, nullptr, &dwType, reinterpret_cast<LPBYTE>(regValue), &size);
        RegCloseKey(hKey);
        if (result != ERROR_SUCCESS) {
            return false;
        }

        wchar_t exePath[MAX_PATH];
        GetModuleFileName(nullptr, exePath, MAX_PATH);

        std::wstring regPath = regValue;
        const std::wstring currentPath = exePath;

        if (!regPath.empty() && regPath[0] == L'\"') {
            const size_t endQuote = regPath.find(L'\"', 1);
            if (endQuote != std::wstring::npos) {
                regPath = regPath.substr(1, endQuote - 1);
            }
        }

        return _wcsicmp(regPath.c_str(), currentPath.c_str()) == 0;
    }

    bool TrayManager::SetStartup(const bool enable) {
        wchar_t path[MAX_PATH];
        GetModuleFileName(nullptr, path, MAX_PATH);
        HKEY hKey = nullptr;
        LONG result =
            RegOpenKeyEx(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hKey);
        if (result != ERROR_SUCCESS) {
            return false;
        }
        if (enable) {
            const std::wstring exePath = L"\"" + std::wstring(path) + L"\"";
            result = RegSetValueEx(hKey, windowName, 0, REG_SZ, reinterpret_cast<const BYTE *>(exePath.c_str()),
                                   (exePath.size() + 1) * sizeof(wchar_t));
        } else {
            result = RegDeleteValue(hKey, windowName);
            if (result == ERROR_FILE_NOT_FOUND) {
                result = ERROR_SUCCESS;
            }
        }
        RegCloseKey(hKey);
        return result == ERROR_SUCCESS;
    }
} // namespace v1_platform_win32
