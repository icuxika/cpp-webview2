#pragma once

#include "platform.h"

#include <shellapi.h>

namespace v1_platform_win32 {
    class TrayManager {
      public:
        explicit TrayManager(HWND hWnd, PCWSTR windowName);

        ~TrayManager();

        void Initialize();

        void HandleMessage(LPARAM lParam) const;

        void HandleItemMessage(WPARAM wParam);

      private:
        HWND hWnd;
        PCWSTR windowName;
        NOTIFYICONDATA nid = {};
        HMENU trayMenu = nullptr;

        bool IsApplicationRunningAsAdmin();

        bool IsStartupEnable();

        bool SetStartup(const bool enable);
    };
} // namespace v1_platform_win32
