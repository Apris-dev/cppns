#pragma once

#include <string>
#include <stdexcept>
#include <vector>
#include <iostream>

#include "PlatformDefinition.h"
#include "Env.h"

#if USING_WINDOWS
    #include <windows.h>
    #include <libloaderapi.h>
#elif USING_LINUX
    #include <unistd.h>
#elif USING_APPLE
    #include <mach-o/dyld.h>
#endif

//inline std::string gTempPath = std::filesystem::temp_directory_path().string();

inline std::string gExecutablePath = []() -> std::string { // NOLINT
    std::string path;

    // Try to look for the executable path set by the bootstrapper, if it was set
    if (const auto envDir = Env::get(CPPNS_EXECUTABLE_PATH_ENV); envDir.has_value() && !envDir->empty()) {
        path = *envDir;

        if (path.back() != PATH_SEPARATOR) {
            path += PATH_SEPARATOR;
        }
    } else {
#if USING_WINDOWS
        std::vector<char> buffer(MAX_PATH);
        while (true) {
            const DWORD len = GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));

            if (len == 0)
                throw std::runtime_error("GetModuleFileNameA failed to resolve the executable path!");

            if (len < buffer.size()) {
                path.assign(buffer.data(), len);
                break;
            }

            // This happens when the path is truncated, so double the buffer and retry.
            buffer.resize(buffer.size() * 2);
        }
#elif USING_LINUX
        std::vector<char> buffer(4096);
        while (true) {
            const ssize_t len = readlink("/proc/self/exe", buffer.data(), buffer.size());

            if (len < 0)
                throw std::runtime_error("readlink(\"/proc/self/exe\") failed to resolve the executable path!");

            if (static_cast<size_t>(len) < buffer.size()) {
                path.assign(buffer.data(), static_cast<size_t>(len));
                break;
            }

            // This happens when the path is truncated, so double the buffer and retry.
            buffer.resize(buffer.size() * 2);
        }
#elif USING_APPLE
        std::vector<char> buffer(PATH_MAX);
        uint32_t size = static_cast<uint32_t>(buffer.size());

        if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
            // Retry with the size that GetExecutablePath returned
            buffer.resize(size);
            if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
                throw std::runtime_error("_NSGetExecutablePath failed to resolve the executable path!");
            }
        }

        char resolved[PATH_MAX];
        if (realpath(buffer.data(), resolved) == nullptr) {
            throw std::runtime_error("realpath failed to resolve the executable path!");
        }
        path = std::string(resolved);
#else
        throw std::runtime_error("Could not resolve executable path, platform not implemented!");
#endif

        const auto loc = path.find_last_of(PATH_SEPARATOR, path.size() - 2);
        if (loc == std::string::npos) {
            throw std::runtime_error("Resolved executable path has no directory separator: " + path);
        }
        path.erase(loc + 1);
    }

#ifdef USING_DEBUG
    // Change binary dir to root instead for debug builds
    for (size_t i = path.length() - 1; i > 0; --i) {
        if (path.substr(0, i) == DEBUG_BINARY_ROOT_DIR) {
            path = DEBUG_ROOT_DIR + path.substr(i);
            break;
        }
    }
#endif

    return path;
}();