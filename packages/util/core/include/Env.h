#pragma once

#include <optional>
#include <string>
#include <cstdlib>

// Use platform specific env functions to avoid warnings and keep thread safety
namespace Env {
    inline std::optional<std::string> get(const char* inName) {
#if USING_MSVC
        char* buffer = nullptr;
        size_t size = 0;
        if (_dupenv_s(&buffer, &size, inName) != 0 || buffer == nullptr) {
            return std::nullopt;
        }
        std::string value(buffer);
        free(buffer);
        return value;
#else
        const char* value = std::getenv(inName);
        if (value == nullptr) {
            return std::nullopt;
        }
        return std::string(value);
#endif
    }

    inline void set(const char* inName, const char* inValue) {
#if USING_WINDOWS
        _putenv_s(inName, inValue);
#else
        setenv(inName, inValue, 1);
#endif
    }

    inline void clear(const char* inName) {
#if USING_WINDOWS
        _putenv_s(inName, "");
#else
        unsetenv(inName);
#endif
    }
}