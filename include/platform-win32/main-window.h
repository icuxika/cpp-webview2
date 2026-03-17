#pragma once

#include "tray-manager.h"

#include <functional>
#include <memory>
#include <string>

namespace v1_platform_win32 {
    template <class DERIVED_TYPE> class BaseWindow {
      public:
        virtual ~BaseWindow() = default;

        static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
            DERIVED_TYPE *pThis = nullptr;

            if (uMsg == WM_NCCREATE) {
                const auto pCreate = reinterpret_cast<CREATESTRUCT *>(lParam);
                pThis = static_cast<DERIVED_TYPE *>(pCreate->lpCreateParams);
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));

                pThis->m_hwnd = hwnd;
            } else {
                pThis = reinterpret_cast<DERIVED_TYPE *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
            }
            if (pThis) {
                return pThis->HandleMessage(uMsg, wParam, lParam);
            }
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
        }

        BaseWindow() : m_hwnd(nullptr) {}

        BOOL Create(DWORD dwStyle = WS_OVERLAPPEDWINDOW, DWORD dwExStyle = 0, int x = CW_USEDEFAULT,
                    int y = CW_USEDEFAULT, int nWidth = CW_USEDEFAULT, int nHeight = CW_USEDEFAULT,
                    HWND hWndParent = nullptr, HMENU hMenu = nullptr) {

            WNDCLASSEX wc = {};
            wc.cbSize = sizeof(WNDCLASSEX);
            wc.style = CS_HREDRAW | CS_VREDRAW;
            wc.lpfnWndProc = DERIVED_TYPE::WindowProc;
            wc.cbClsExtra = 0;
            wc.cbWndExtra = 0;
            wc.hInstance = GetModuleHandle(nullptr);
            wc.hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(301));
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
            wc.lpszMenuName = nullptr;
            wc.lpszClassName = ClassName();
            wc.hIconSm = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(301));
            RegisterClassEx(&wc);

            m_hwnd = CreateWindowEx(dwExStyle, ClassName(), WindowName(), dwStyle, x, y, nWidth, nHeight, hWndParent,
                                    hMenu, GetModuleHandle(nullptr), this);

            return (m_hwnd ? TRUE : FALSE);
        }

        HWND Window() const { return m_hwnd; }

      protected:
        virtual PCWSTR ClassName() const = 0;

        virtual PCWSTR WindowName() const = 0;

        virtual LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) = 0;

        HWND m_hwnd;
    };

    class MainWindow final : public BaseWindow<MainWindow> {
      public:
        MainWindow(PCWSTR className, PCWSTR windowName);

        PCWSTR ClassName() const override { return className; }
        PCWSTR WindowName() const override { return windowName; }

        LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) override;

        void Show() const;
        void RunMessageLoop();

        std::function<void(const RECT &)> sizeChangeCallback;

      private:
        PCWSTR className;
        PCWSTR windowName;
        std::wstring copyMessage;
        std::unique_ptr<TrayManager> trayManagerPtr;

        void InitializeMenu() const;
    };
} // namespace v1_platform_win32
