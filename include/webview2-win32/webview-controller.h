#pragma once

#include <Windows.h>

// clang-format off
#include <wrl.h>
#include <wil/com.h>
#include "WebView2.h"
// clang-format on

namespace v1_webview2_win32 {
    class WebviewController {
      public:
        WebviewController(HWND hwnd, std::wstring distPath, std::wstring userDataFolder);
        ~WebviewController();
        void Initialize();
        void Resize(const RECT &bounds) const;

      private:
        HWND hwnd;
        std::wstring distPath;
        std::wstring userDataFolder;
        wil::com_ptr<ICoreWebView2Controller> webviewController;
        wil::com_ptr<ICoreWebView2> webview;
        std::wstring user_data_folder_;
    };
} // namespace v1_webview2_win32
