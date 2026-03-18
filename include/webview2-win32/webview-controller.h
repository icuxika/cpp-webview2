#pragma once

#include <Windows.h>

// clang-format off
#include <wrl.h>
#include <wil/com.h>
#include "WebView2.h"

#include <unordered_map>
// clang-format on

namespace v1_webview2_win32 {
    class WebviewController {
      public:
        WebviewController(HWND hwnd, std::wstring userDataFolder, std::wstring distPath);
        WebviewController(HWND hwnd, std::wstring userDataFolder,
                          const std::unordered_map<std::wstring, int> &resourceMap);
        ~WebviewController();
        void Initialize();
        void Resize(const RECT &bounds) const;

      private:
        HWND hwnd;
        wil::com_ptr<ICoreWebView2Controller> webviewController;
        wil::com_ptr<ICoreWebView2> webview;
        wil::com_ptr<ICoreWebView2Environment> environment;
        boolean isVirtualHostMapping;
        std::wstring userDataFolder;
        std::wstring distPath;
        std::unordered_map<std::wstring, int> resourceMap;

        wil::com_ptr<IStream> LoadStreamFromResource(int id);
        std::wstring GetContentTypeHeader(std::wstring url);

        static constexpr std::wstring_view hostName = L"appassets.example";
        static constexpr std::wstring_view prefix = L"https://appassets.example/";
    };
} // namespace v1_webview2_win32
