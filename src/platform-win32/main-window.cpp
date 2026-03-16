#include "platform-win32/main-window.h"

namespace v1_platform_win32 {
    MainWindow::MainWindow(PCWSTR className, PCWSTR windowName) : className(className), windowName(windowName) {}

    LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
        switch (uMsg) {
        case WM_CREATE:
            InitializeMenu();
            trayManagerPtr = std::make_unique<TrayManager>(m_hwnd, WindowName());
            trayManagerPtr->Initialize();
            break;
        case WM_SIZE: {
            RECT bounds;
            GetClientRect(m_hwnd, &bounds);
            if (sizeChangeCallback) {
                sizeChangeCallback(bounds);
            }
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
            case 101:
                MessageBox(m_hwnd, L"新建文件", L"提示", MB_OK);
                break;
            case 102:
                PostMessage(m_hwnd, WM_CLOSE, 0, 0);
                break;
            case 1002: {
                if (this->trayManagerPtr) {
                    this->trayManagerPtr->HandleItemMessage(wParam);
                }
                break;
            }
            case 1003: {
                if (this->trayManagerPtr) {
                    this->trayManagerPtr->HandleItemMessage(wParam);
                }
                break;
            }
            default:;
            }
            break;
        case WM_COPYDATA: {
            PCOPYDATASTRUCT pCDS = reinterpret_cast<PCOPYDATASTRUCT>(lParam);
            switch (pCDS->dwData) {
            case 1: {
                std::wstring received(static_cast<wchar_t *>(pCDS->lpData), pCDS->cbData / sizeof(wchar_t));
                copyMessage = received;
                PostMessage(m_hwnd, WM_APP + 1, 0, 0);
                break;
            }
            default:;
            }
            break;
        }
        case WM_APP + 1: {
            MessageBox(m_hwnd, copyMessage.c_str(), L"浏览器唤起", MB_OK);
            break;
        }
        case WM_USER + 1: {
            if (this->trayManagerPtr) {
                this->trayManagerPtr->HandleMessage(lParam);
            }
            break;
        }
        case WM_CLOSE:
            if (MessageBox(m_hwnd, L"是否退出程序?\n点击“否”将最小化到托盘。", L"退出确认",
                           MB_ICONQUESTION | MB_YESNO) == IDYES) {
                DestroyWindow(m_hwnd);
            } else {
                ShowWindow(m_hwnd, SW_HIDE);
            }
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
        }
        return 0;
    }

    void MainWindow::InitializeMenu() const {
        HMENU hMenu = CreateMenu();
        HMENU hFileMenu = CreatePopupMenu();
        AppendMenu(hFileMenu, MF_STRING, 101, L"新建");
        AppendMenu(hFileMenu, MF_STRING, 102, L"退出");
        AppendMenu(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hFileMenu), L"文件");
        SetMenu(m_hwnd, hMenu);
    }

    void MainWindow::Show() const {
        ShowWindow(m_hwnd, SW_SHOW);
        UpdateWindow(m_hwnd);
    }

    void MainWindow::RunMessageLoop() {
        MSG msg = {};
        while (GetMessage(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
} // namespace v1_platform_win32
