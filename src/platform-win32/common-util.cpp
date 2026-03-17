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
        const HRSRC hRes = FindResource(nullptr, MAKEINTRESOURCE(id), type);
        DWORD size = SizeofResource(GetModuleHandle(nullptr), hRes);
        HGLOBAL hGlobal = LoadResource(GetModuleHandle(nullptr), hRes);
        LPVOID pBuffer = LockResource(hGlobal);
        std::vector<char> buffer(size);
        memcpy(buffer.data(), pBuffer, size);
        return buffer;
    }

    std::string CommonUtil::LoadStringFromResource(const int id, const LPCWSTR type) {
        auto data = LoadDataFromResource(id, type);
        return {data.begin(), data.end()};
    }
} // namespace v1_platform_win32
