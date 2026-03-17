#include <utility>

#include "WebView2.h"
#include "webview2-win32/webview-controller.h"

using namespace Microsoft::WRL;

namespace v1_webview2_win32 {
    WebviewController::WebviewController(HWND hwnd, std::wstring distPath)
        : hwnd(hwnd), distPath(std::move(distPath)) {}

    WebviewController::~WebviewController() {
        if (webviewController) {
            webviewController->Close();
        }
    }

    void WebviewController::Initialize() {
        CreateCoreWebView2EnvironmentWithOptions(
            nullptr, nullptr, nullptr,
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([this](HRESULT result,
                                                                                        ICoreWebView2Environment *env)
                                                                                     -> HRESULT {
                // Create a CoreWebView2Controller and get the associated CoreWebView2 whose parent is the main window
                // hWnd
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

                        // Add a few settings for the webview
                        // The demo step is redundant since the values are the default settings
                        wil::com_ptr<ICoreWebView2Settings> settings;
                        webview->get_Settings(&settings);
                        settings->put_IsScriptEnabled(TRUE);
                        settings->put_AreDefaultScriptDialogsEnabled(TRUE);
                        settings->put_IsWebMessageEnabled(TRUE);

                        // Resize WebView to fit the bounds of the parent window
                        RECT bounds;
                        GetClientRect(hwnd, &bounds);
                        webviewController->put_Bounds(bounds);

                        if (auto webview3 = webview.try_query<ICoreWebView2_3>()) {
                            webview3->SetVirtualHostNameToFolderMapping(L"appassets.example", distPath.c_str(),
                                                                        COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY);
                        }

                        // webview->OpenDevToolsWindow();
                        // Schedule an async task to navigate to Bing
                        webview->Navigate(L"https://appassets.example/index.html");

                        // <NavigationEvents>
                        // Step 4 - Navigation events
                        // register an ICoreWebView2NavigationStartingEventHandler to cancel any non-https navigation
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
                        // </NavigationEvents>

                        // <Scripting>
                        // Step 5 - Scripting
                        // Schedule an async task to add initialization script that freezes the Object object
                        webview->AddScriptToExecuteOnDocumentCreated(L"Object.freeze(Object);", nullptr);
                        // Schedule an async task to get the document URL
                        webview->ExecuteScript(L"window.document.URL;",
                                               Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                                                   [](HRESULT errorCode, LPCWSTR resultObjectAsJson) -> HRESULT {
                                                       LPCWSTR URL = resultObjectAsJson;
                                                       // doSomethingWithURL(URL);
                                                       return S_OK;
                                                   })
                                                   .Get());
                        // </Scripting>

                        // <CommunicationHostWeb>
                        // Step 6 - Communication between host and web content
                        // Set an event handler for the host to return received message back to the web content
                        webview->add_WebMessageReceived(
                            Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                [](ICoreWebView2 *webview, ICoreWebView2WebMessageReceivedEventArgs *args) -> HRESULT {
                                    wil::unique_cotaskmem_string message;
                                    args->TryGetWebMessageAsString(&message);
                                    // processMessage(&message);
                                    webview->PostWebMessageAsString(message.get());
                                    return S_OK;
                                })
                                .Get(),
                            &token);

                        // Schedule an async task to add initialization script that
                        // 1) Add an listener to print message from the host
                        // 2) Post document URL to the host
                        webview->AddScriptToExecuteOnDocumentCreated(
                            L"window.chrome.webview.addEventListener(\'message\', event => alert(event.data));"
                            L"window.chrome.webview.postMessage(window.document.URL);",
                            nullptr);
                        // </CommunicationHostWeb>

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
