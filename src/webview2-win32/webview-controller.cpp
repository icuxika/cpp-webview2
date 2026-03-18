#include <utility>

#include "WebView2.h"
#include "webview2-win32/webview-controller.h"

#include <iostream>
#include <shlwapi.h>

using namespace Microsoft::WRL;

namespace v1_webview2_win32 {
    WebviewController::WebviewController(HWND hwnd, std::wstring userDataFolder, std::wstring distPath)
        : hwnd(hwnd), userDataFolder(std::move(userDataFolder)), distPath(std::move(distPath)) {
        isVirtualHostMapping = true;
    }

    WebviewController::WebviewController(HWND hwnd, std::wstring userDataFolder,
                                         const std::unordered_map<std::wstring, int> &resourceMap)
        : hwnd(hwnd), userDataFolder(std::move(userDataFolder)), resourceMap(resourceMap) {
        isVirtualHostMapping = false;
    }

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

                        wil::com_ptr<ICoreWebView2_2> webview2;
                        webview->QueryInterface(IID_PPV_ARGS(&webview2));
                        webview2->get_Environment(&environment);

                        EventRegistrationToken token;
                        webview->add_NavigationStarting(
                            Callback<ICoreWebView2NavigationStartingEventHandler>(
                                [](ICoreWebView2 *webview, ICoreWebView2NavigationStartingEventArgs *args) -> HRESULT {
                                    wil::unique_cotaskmem_string uri;
                                    args->get_Uri(&uri);
                                    std::wstring source(uri.get());
                                    if (!source.starts_with(L"https")) {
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

                        // MessageBox(nullptr, isVirtualHostMapping ? L"启用虚拟主机映射" : L"请求拦截",
                        // L"提示", MB_OK);
                        if (isVirtualHostMapping) {
                            if (auto webview3 = webview.try_query<ICoreWebView2_3>()) {
                                webview3->SetVirtualHostNameToFolderMapping(
                                    std::wstring(hostName).c_str(), distPath.c_str(),
                                    COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY);
                            }
                        } else {
                            webview->AddWebResourceRequestedFilter(std::wstring(prefix).append(L"*").c_str(),
                                                                   COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
                            webview->add_WebResourceRequested(
                                Callback<ICoreWebView2WebResourceRequestedEventHandler>(
                                    [this](ICoreWebView2 *sender, ICoreWebView2WebResourceRequestedEventArgs *args) {
                                        COREWEBVIEW2_WEB_RESOURCE_CONTEXT resourceContext;
                                        args->get_ResourceContext(&resourceContext);

                                        wil::com_ptr<ICoreWebView2WebResourceRequest> request;
                                        args->get_Request(&request);

                                        wil::unique_cotaskmem_string uri;
                                        request->get_Uri(&uri);

                                        std::wstring url(uri.get());

                                        int id;
                                        if (const std::wstring key = url.substr(prefix.length());
                                            resourceMap.contains(key)) {
                                            id = resourceMap[key];
                                        } else {
                                            return S_OK;
                                        }

                                        const wil::com_ptr<IStream> stream = LoadStreamFromResource(id);
                                        if (!stream) {
                                            return S_OK;
                                        }
                                        wil::com_ptr<ICoreWebView2WebResourceResponse> response;

                                        // MessageBox(nullptr, url.c_str(), L"提示", MB_OK);
                                        std::wstring header = GetContentTypeHeader(url);
                                        environment->CreateWebResourceResponse(stream.get(), 200, L"OK", header.c_str(),
                                                                               &response);
                                        args->put_Response(response.get());
                                        return S_OK;
                                    })
                                    .Get(),
                                &token);
                        }

                        webview->OpenDevToolsWindow();
                        webview->Navigate(std::wstring(prefix).append(L"index.html").c_str());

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

    wil::com_ptr<IStream> WebviewController::LoadStreamFromResource(int id) {
        const HMODULE hModule = GetModuleHandle(nullptr);

        HRSRC hRes = FindResource(hModule, MAKEINTRESOURCE(id), RT_RCDATA);
        if (!hRes) {
            return nullptr;
        }

        const DWORD size = SizeofResource(hModule, hRes);

        const HGLOBAL hGlobal = LoadResource(hModule, hRes);
        if (!hGlobal) {
            return nullptr;
        }

        LPVOID pBuffer = LockResource(hGlobal);
        if (!pBuffer) {
            return nullptr;
        }

        return {SHCreateMemStream(static_cast<const BYTE *>(pBuffer), size)};
    }

    std::wstring WebviewController::GetContentTypeHeader(std::wstring url) {
        std::wstring mediaType;
        if (url.ends_with(L".html")) {
            mediaType = L"text/html; charset=utf-8";
        } else if (url.ends_with(L".js")) {
            mediaType = L"text/javascript; charset=utf-8";
        } else if (url.ends_with(L".css")) {
            mediaType = L"text/css";
        } else if (url.ends_with(L".gif")) {
            mediaType = L"image/gif";
        } else if (url.ends_with(L".jpg") || url.ends_with(L".jpeg")) {
            mediaType = L"image/jpeg";
        } else if (url.ends_with(L".png")) {
            mediaType = L"image/png";
        } else if (url.ends_with(L".svg")) {
            mediaType = L"image/svg+xml";
        } else if (url.ends_with(L".webp")) {
            mediaType = L"image/webp";
        } else if (url.ends_with(L".bmp")) {
            mediaType = L"image/bmp";
        } else if (url.ends_with(L".ico")) {
            mediaType = L"image/x-icon";
        } else if (url.ends_with(L".tif")) {
            mediaType = L"image/tiff";
        } else {
            mediaType = L"application/octet-stream";
        }
        return std::wstring(L"Content-Type: ").append(mediaType);
    }

} // namespace v1_webview2_win32
