#pragma once

#include "platform.h"
#include <string>

namespace v1_platform_win32 {
    class Singleton {
      public:
        Singleton(PCWSTR className, PCWSTR windowName, const std::wstring &mutexName);

        ~Singleton();

        bool IsApplicationRunning();

        void CallPrevInstance(const std::wstring &msg) const;

      private:
        PCWSTR className;
        PCWSTR windowName;
        const std::wstring mutexName;
        HANDLE mutex = nullptr;
    };
} // namespace v1_platform_win32
