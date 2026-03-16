#include "platform-win32/main-window.h"
#include "platform-win32/singleton.h"
#include "webview2-win32/webview-controller.h"

#include <iostream>

#include <iomanip>

inline constexpr auto className = L"CppWebview2Class";
inline constexpr auto windowName = L"CppWebview2";

int main(int argc, char *argv[]) {
    std::cout << "argc == " << argc << std::endl;
    for (int ndx{}; ndx != argc; ++ndx) {
        std::cout << "argv[" << ndx << "] == " << std::quoted(argv[ndx]) << std::endl;
    }
    std::cout << "argv[" << argc << "] == " << static_cast<void *>(argv[argc]) << std::endl;

    SetProcessDPIAware();

    std::unique_ptr<v1_platform_win32::Singleton> singletonPtr =
        std::make_unique<v1_platform_win32::Singleton>(className, windowName, windowName);

    if (singletonPtr->IsApplicationRunning()) {
        singletonPtr->CallPrevInstance(L"测试消息");
        return 0;
    }

    v1_platform_win32::MainWindow mainWindow(className, windowName);
    if (!mainWindow.Create()) {
        return 0;
    }

    mainWindow.Show();

    v1_webview2_win32::WebviewController webviewController(mainWindow.Window());
    webviewController.Initialize();
    mainWindow.sizeChangeCallback = [&webviewController](const RECT &bounds) { webviewController.Resize(bounds); };

    mainWindow.RunMessageLoop();
    return 0;
}
