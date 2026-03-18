#include "platform-win32/common-util.h"
#include "platform-win32/main-window.h"
#include "platform-win32/singleton.h"
#include "webview2-win32/webview-controller.h"

#include <iostream>

#include <Shlobj.h>
#include <cxxopts/cxxopts.hpp>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

inline constexpr auto className = L"CppWebview2Class";
inline constexpr auto windowName = L"CppWebview2";

std::string_view TrimLeft(const std::string_view s) noexcept {
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) {
        ++i;
    }
    return s.substr(i);
}

std::string_view TrimRight(const std::string_view s) noexcept {
    size_t i = s.size();
    while (i > 0 && std::isspace(static_cast<unsigned char>(s[i - 1]))) {
        --i;
    }
    return s.substr(0, i);
}

std::string_view Trim(const std::string_view s) noexcept { return TrimRight(TrimLeft(s)); }

std::string TrimCopy(std::string_view s) {
    s = Trim(s);
    return std::string(s);
}

std::filesystem::path GetDistFolder() {
    std::string version = v1_platform_win32::CommonUtil::LoadStringFromResource(999, RT_RCDATA);
    std::filesystem::path appAssets = v1_platform_win32::CommonUtil::GetLocalAppDataFolder(windowName) / L"appAssets";
    std::filesystem::create_directories(appAssets);
    std::filesystem::path verFile = appAssets / L".ver";
    std::filesystem::path dist = appAssets / L"dist";
    if (std::filesystem::exists(verFile)) {
        std::ifstream f(verFile);
        std::string cached;
        f >> cached;
        if (cached == version) {
            std::cout << "前端版本没有变化" << std::endl;
            return dist;
        }
        std::cout << "检测到新版本: " << version << std::endl;
    }

    std::filesystem::remove_all(dist);
    std::filesystem::create_directories(dist);

    std::string index = v1_platform_win32::CommonUtil::LoadStringFromResource(1000, RT_RCDATA);
    std::unordered_map<int, std::string> map;
    std::istringstream ss(index);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty()) {
            continue;
        }
        auto pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }
        int id = std::stoi(line.substr(0, pos));
        std::string rel = line.substr(pos + 1);
        map[id] = rel;
    }

    for (auto &[id, rel] : map) {
        std::vector<char> data = v1_platform_win32::CommonUtil::LoadDataFromResource(id, RT_RCDATA);

        std::filesystem::path fullPath = dist / Trim(rel);
        std::filesystem::create_directories(fullPath.parent_path());
        if (auto parent = fullPath.parent_path(); !std::filesystem::exists(parent)) {
            std::cerr << "Failed to create parent directory: " << parent << std::endl;
        }
        if (std::ofstream ofs(fullPath, std::ios::binary); !ofs.is_open()) {
            std::cerr << "Failed to open file: " << fullPath << std::endl;
        } else {
            ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
        }
    }

    std::ofstream f(verFile);
    f << version;

    return dist;
}

std::unordered_map<std::wstring, int> GetResourceMap() {
    std::string index = v1_platform_win32::CommonUtil::LoadStringFromResource(1000, RT_RCDATA);
    std::unordered_map<std::wstring, int> map;
    std::istringstream ss(index);
    std::string line;
    while (std::getline(ss, line)) {
        if (line.empty()) {
            continue;
        }
        auto pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }
        int id = std::stoi(line.substr(0, pos));
        std::string rel = line.substr(pos + 1);
        map[v1_platform_win32::CommonUtil::StringToWString(TrimCopy(rel))] = id;
    }
    return map;
}

int main(int argc, char *argv[]) {
    std::cout << "argc == " << argc << std::endl;
    for (int ndx{}; ndx != argc; ++ndx) {
        std::cout << "argv[" << ndx << "] == " << std::quoted(argv[ndx]) << std::endl;
    }
    std::cout << "argv[" << argc << "] == " << static_cast<void *>(argv[argc]) << std::endl;
    cxxopts::Options options("CppWebview2", "CppWebview2");
    options.add_options()("v,virtual", "Sets a mapping between a virtual host name and a folder path.",
                          cxxopts::value<bool>()->default_value("false"));
    auto result = options.parse(argc, argv);
    bool enableVirtualHostMapping = result["virtual"].as<bool>();

    std::unique_ptr<v1_platform_win32::Singleton> singletonPtr =
        std::make_unique<v1_platform_win32::Singleton>(className, windowName, windowName);

    if (singletonPtr->IsApplicationRunning()) {
        singletonPtr->CallPrevInstance(L"测试消息");
        return 0;
    }

    v1_platform_win32::MainWindow mainWindow(className, windowName);
    if (!mainWindow.Create()) {
        return -1;
    }

    mainWindow.Show();

    std::unique_ptr<v1_webview2_win32::WebviewController> webviewController;
    if (enableVirtualHostMapping) {
        webviewController = std::make_unique<v1_webview2_win32::WebviewController>(
            mainWindow.Window(), v1_platform_win32::CommonUtil::GetLocalAppDataFolder(windowName).wstring(),
            GetDistFolder().wstring());
    } else {
        webviewController = std::make_unique<v1_webview2_win32::WebviewController>(
            mainWindow.Window(), v1_platform_win32::CommonUtil::GetLocalAppDataFolder(windowName).wstring(),
            GetResourceMap());
    }
    webviewController->Initialize();

    mainWindow.sizeChangeCallback = [&webviewController](const RECT &bounds) { webviewController->Resize(bounds); };

    mainWindow.RunMessageLoop();
    return 0;
}
