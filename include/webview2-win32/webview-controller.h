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
        WebviewController(HWND hwnd, std::wstring distPath);
        ~WebviewController();
        void Initialize();
        void Resize(const RECT &bounds) const;

      private:
        HWND hwnd;
        std::wstring distPath;
        wil::com_ptr<ICoreWebView2Controller> webviewController;
        wil::com_ptr<ICoreWebView2> webview;
    };
} // namespace v1_webview2_win32
