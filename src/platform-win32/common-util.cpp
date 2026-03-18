#include "platform-win32/common-util.h"
#include <ShlObj.h>

namespace v1_platform_win32 {
    std::filesystem::path CommonUtil::GetLocalAppDataFolder(const std::wstring &applicationFolderName) {
        PWSTR path = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path))) {
            const std::filesystem::path localAppData(path);
            CoTaskMemFree(path);
            std::filesystem::path appPath = localAppData / applicationFolderName;
            std::filesystem::create_directories(appPath);
            return appPath;
        }
        throw std::runtime_error("Get LOCALAPPDATA failed");
    }

    std::vector<char> CommonUtil::LoadDataFromResource(const int id, const LPCWSTR type) {
        const HMODULE hModule = GetModuleHandle(nullptr);
        const HRSRC hRes = FindResource(hModule, MAKEINTRESOURCE(id), type);
        DWORD size = SizeofResource(hModule, hRes);
        HGLOBAL hGlobal = LoadResource(hModule, hRes);
        LPVOID pBuffer = LockResource(hGlobal);
        std::vector<char> buffer(size);
        memcpy(buffer.data(), pBuffer, size);
        return buffer;
    }

    std::string CommonUtil::LoadStringFromResource(const int id, const LPCWSTR type) {
        auto data = LoadDataFromResource(id, type);
        return {data.begin(), data.end()};
    }

    std::string CommonUtil::WStringToString(const std::wstring &wStr) {
        if (wStr.empty())
            return {};

        const int sizeNeededForMultiByte = WideCharToMultiByte(
            CP_UTF8,
            0,
            wStr.data(),
            static_cast<int>(wStr.size()),
            nullptr,
            0,
            nullptr,
            nullptr
            );
        if (sizeNeededForMultiByte <= 0) {
            return {};
        }

        std::string str(sizeNeededForMultiByte, 0);

        WideCharToMultiByte(
            CP_UTF8,
            0,
            wStr.data(),
            static_cast<int>(wStr.size()),
            str.data(),
            sizeNeededForMultiByte,
            nullptr,
            nullptr
            );
        return str;
    }

    std::wstring CommonUtil::StringToWString(const std::string &str) {
        if (str.empty()) {
            return {};
        }

        const int sizeNeededForWideChar = MultiByteToWideChar(
            CP_UTF8,
            0,
            str.data(),
            static_cast<int>(str.size()),
            nullptr,
            0
            );

        if (sizeNeededForWideChar <= 0) {
            return {};
        }

        std::wstring wStr(sizeNeededForWideChar, L'\0');

        MultiByteToWideChar(
            CP_UTF8,
            0,
            str.data(),
            static_cast<int>(str.size()),
            wStr.data(),
            sizeNeededForWideChar
            );

        return wStr;
    }
} // namespace v1_platform_win32
