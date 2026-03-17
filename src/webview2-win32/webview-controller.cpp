#include <utility>

#include "WebView2.h"
#include "webview2-win32/webview-controller.h"

#include <iostream>

using namespace Microsoft::WRL;

namespace v1_webview2_win32 {
    WebviewController::WebviewController(HWND hwnd, std::wstring distPath, std::wstring userDataFolder)
        : hwnd(hwnd), distPath(std::move(distPath)), userDataFolder(std::move(userDataFolder)) {}

    WebviewController::~WebviewController() {
        if (webviewController) {
            webviewController->Close();
        }
    }

    void WebviewController::Initialize() {
        CreateCoreWebView2EnvironmentWithOptions(
            nullptr, userDataFolder.c_str(), nullptr,
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([this](HRESULT result,
                                                                                        ICoreWebView2Environment *env)
                                                                                     -> HRESULT {
                env->CreateCoreWebView2Controller(
                    hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([this](
                                                                                            HRESULT result,
                                                                                            ICoreWebView2Controller *
                                                                                                controller) -> HRESULT {
                        if (controller != nullptr) {
                            webviewController = controller;
                            webviewController->get_CoreWebView2(&webview);
                        }

                        wil::com_ptr<ICoreWebView2Settings> settings;
                        webview->get_Settings(&settings);
                        settings->put_IsScriptEnabled(TRUE);
                        settings->put_AreDefaultScriptDialogsEnabled(TRUE);
                        settings->put_IsWebMessageEnabled(TRUE);
                        settings->put_AreDevToolsEnabled(TRUE);

                        RECT bounds;
                        GetClientRect(hwnd, &bounds);
                        webviewController->put_Bounds(bounds);

                        if (auto webview3 = webview.try_query<ICoreWebView2_3>()) {
                            webview3->SetVirtualHostNameToFolderMapping(L"appassets.example", distPath.c_str(),
                                                                        COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY);
                        }
                        // webview->OpenDevToolsWindow();
                        webview->Navigate(L"https://appassets.example/index.html");

                        EventRegistrationToken token;
                        webview->add_NavigationStarting(
                            Callback<ICoreWebView2NavigationStartingEventHandler>(
                                [](ICoreWebView2 *webview, ICoreWebView2NavigationStartingEventArgs *args) -> HRESULT {
                                    wil::unique_cotaskmem_string uri;
                                    args->get_Uri(&uri);
                                    std::wstring source(uri.get());
                                    if (source.substr(0, 5) != L"https") {
                                        args->put_Cancel(true);
                                    }
                                    return S_OK;
                                })
                                .Get(),
                            &token);
                        webview->add_WebMessageReceived(
                            Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                [](ICoreWebView2 *webview, ICoreWebView2WebMessageReceivedEventArgs *args) -> HRESULT {
                                    wil::unique_cotaskmem_string message;
                                    args->get_WebMessageAsJson(&message);
                                    // processMessage(&message);
                                    MessageBox(nullptr, message.get(), L"收到消息", MB_OK);
                                    webview->PostWebMessageAsString(message.get());
                                    return S_OK;
                                })
                                .Get(),
                            &token);
                        return S_OK;
                    }).Get());
                return S_OK;
            }).Get());
    }

    void WebviewController::Resize(const RECT &bounds) const {
        if (webviewController) {
            webviewController->put_Bounds(bounds);
        }
    }
} // namespace v1_webview2_win32
