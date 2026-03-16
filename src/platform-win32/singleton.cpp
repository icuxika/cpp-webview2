#include "platform-win32/singleton.h"

namespace v1_platform_win32 {
    Singleton::Singleton(PCWSTR className, PCWSTR windowName, const std::wstring &mutexName)
        : className(className), windowName(windowName), mutexName(mutexName) {}

    Singleton::~Singleton() {
        if (mutex) {
            CloseHandle(mutex);
        }
    }

    bool Singleton::IsApplicationRunning() {
        mutex = CreateMutex(nullptr, false, mutexName.c_str());
        if (mutex != nullptr) {
            if (GetLastError() == ERROR_ALREADY_EXISTS) {
                CloseHandle(mutex);
                mutex = nullptr;
                return true;
            }
            return false;
        }
        // 这里暂不判断CreateMutex创建失败的情况
        return false;
    }

    void Singleton::CallPrevInstance(const std::wstring &msg) const {
        if (const HWND hWnd = FindWindow(className, windowName)) {
            ShowWindow(hWnd, SW_RESTORE);
            SetForegroundWindow(hWnd);

            COPYDATASTRUCT cds;
            cds.dwData = 1;
            cds.cbData = (msg.size() + 1) * sizeof(wchar_t);
            cds.lpData = (void *)msg.c_str();

            SendMessage(hWnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds));
        }
    }
} // namespace v1_platform_win32
