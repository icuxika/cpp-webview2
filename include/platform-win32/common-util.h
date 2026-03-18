#pragma once

#include <Windows.h>
#include <filesystem>

namespace v1_platform_win32 {
    class CommonUtil {
      public:
        static std::filesystem::path GetLocalAppDataFolder(const std::wstring &applicationFolderName);
        static std::vector<char> LoadDataFromResource(const int id, const LPCWSTR type);
        static std::string LoadStringFromResource(const int id, const LPCWSTR type);
        static std::string WStringToString(const std::wstring &wStr);
        static std::wstring StringToWString(const std::string &str);
    };
} // namespace v1_platform_win32
