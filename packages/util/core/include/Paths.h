#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <stdexcept>
#include <vector>
#include <iostream>

#include "Env.h"
#include "ErrorHandling.h"
#include "Layout.h"

#if USING_WINDOWS
    #include <windows.h>
    #include <libloaderapi.h>
#elif USING_LINUX
    #include <unistd.h>
#elif USING_APPLE
    #include <mach-o/dyld.h>
#endif

//inline std::string gTempPath = std::filesystem::temp_directory_path().string();

// The directory the running executable is in, ending in a separator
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

    return path;
}();

namespace Error::Path {
    CREATE_ERROR_TYPE(NoDirectory, "Directory Exception",
        "Could not find one of the OS's directories, the environment variable {} is not set!", Error::Runtime);
}

// clang-format off
/* Where an application keeps its files. Every layout has the files it ships in the root, which is '/usr' for a program
 * in '/usr/bin'. They differ in where the files that a program writes are: PORTABLE has them in the root too, USER in
 * the current user's directories, and SERVICE in the ones that belong to the whole machine.
 *
 *             PORTABLE           USER                                    SERVICE
 * EXECUTABLE  <root>/bin         <root>/bin                              <root>/bin
 * RESOURCES   <root>/resources   <root>/share/<project>                  <root>/share/<project>
 *                                (<root>/resources on Windows)           (<root>/resources on Windows)
 * CONFIG      <root>/config      the user's, then the machine's to read  the machine's
 * DATA        <root>/data        the user's                              the machine's
 * CACHE       <root>/cache       the user's                              the machine's
 *
 * What a program can count on, as an ordinary user or as the account of a service:
 *
 *                        READ               WRITE
 * EXECUTABLE             yes                no (a running one can't be replaced on Windows)
 * RESOURCES              yes                not guaranteed: a system-wide install is read-only
 * CONFIG (user)          yes                yes
 * CONFIG (machine)       if it exists       no, an administrator or installer edits it
 * DATA, CACHE (user)     yes                yes (a cache can be deleted at any time, don't count on it)
 * DATA, CACHE (machine)  if it exists       only if an installer or service manager allowed it
 *
 * A PORTABLE layout is as writable as the place it was unpacked in, and has no machine scope.
 *
 * Directories might not exist yet. CPathArchive creates them, nothing else does. A sandbox (Flatpak, a container, a
 * read-only file system) can take any of this away, so ask CPathArchive::canCreate if a program has to know.
 */
// clang-format on
namespace Path {
    enum class Location : uint8 {
        EXECUTABLE,
        // Files shipped with the application. These may be read-only
        RESOURCES,
        // Settings
        CONFIG,
        // Files the application makes and needs to keep
        DATA,
        // Files the application can make again if they are deleted
        CACHE
    };

    // A PORTABLE layout has no scope, so everything in it is the same for both.
    enum class Scope : uint8 {
        // The current user's own directory
        USER,
        // The directory that belongs to the whole machine, for services and for files an administrator provides
        MACHINE
    };

    // The directory the application is installed in, the parent of the one its executable is in
    [[nodiscard]] inline std::filesystem::path getRoot() {
        // gExecutablePath ends in a separator, so its first parent is itself without it
        return std::filesystem::path(gExecutablePath).parent_path().parent_path();
    }

    // The directory of inLocation relative to the root, in a PORTABLE layout and for the machine's directories on Linux
    [[nodiscard]] inline const char* getRelativeName(const Location inLocation) {
        switch (inLocation) {
        case Location::EXECUTABLE: return "bin";
        case Location::RESOURCES: return gBuildLayout.mResources;
        case Location::CONFIG: return gBuildLayout.mConfig;
        case Location::CACHE: return gBuildLayout.mCache;
        default: return gBuildLayout.mData;
        }
    }

    // Reads a directory out of an environment variable that has to be set
    [[nodiscard]] inline std::filesystem::path getEnvDirectory(const char* inName) {
        const auto directory = Env::get(inName);
        if (!directory.has_value() || directory->empty()) {
            throw Error::Path::NoDirectory(inName);
        }
        return *directory;
    }

#if USING_LINUX
    // The XDG base directory inName, or inDefault inside the user's home if it isn't set. The specification says to ignore relative ones.
    [[nodiscard]] inline std::filesystem::path getXDGDirectory(const char* inName, const char* inDefault) {
        if (const auto directory = Env::get(inName);
            directory.has_value() && std::filesystem::path(*directory).is_absolute()) {
            return *directory;
        }
        return getEnvDirectory("HOME") / inDefault;
    }
#endif

    // The current user's directory for this application's config, data or cache. Data is one deeper, because a program
    // that is installed for one user on Linux has its resources in the same place (~/.local/share/<project>), and the
    // user's files shouldn't be mixed with them.
    [[nodiscard]] inline std::filesystem::path getUserDirectory(const Location inLocation) {
        const std::filesystem::path name = gBuildLayout.mName;
#if USING_WINDOWS
        switch (inLocation) {
        // Follows the user to other machines, so it is only for settings
        case Location::CONFIG:
            return getEnvDirectory("APPDATA") / name;
        case Location::CACHE:
            return getEnvDirectory("LOCALAPPDATA") / name / "cache";
        default:
            return getEnvDirectory("LOCALAPPDATA") / name / "data";
        }
#elif USING_APPLE
        const std::filesystem::path library = getEnvDirectory("HOME") / "Library";
        switch (inLocation) {
        case Location::CONFIG:
            return library / "Application Support" / name / "config";
        case Location::CACHE:
            return library / "Caches" / name;
        default:
            return library / "Application Support" / name / "data";
        }
#else
        switch (inLocation) {
        case Location::CONFIG:
            return getXDGDirectory("XDG_CONFIG_HOME", ".config") / name;
        case Location::CACHE:
            return getXDGDirectory("XDG_CACHE_HOME", ".cache") / name;
        default:
            return getXDGDirectory("XDG_DATA_HOME", ".local/share") / name / "data";
        }
#endif
    }

    // The machine's directory for this application's config, data or cache, if it is installed in inRoot
    [[nodiscard]] inline std::filesystem::path getMachineDirectory(
        const Location inLocation, [[maybe_unused]] const std::filesystem::path& inRoot) {
        [[maybe_unused]] const std::filesystem::path name = gBuildLayout.mName;
#if USING_WINDOWS
        const std::filesystem::path directory = getEnvDirectory("ProgramData") / name;
        switch (inLocation) {
        case Location::CONFIG:
            return directory / "config";
        case Location::CACHE:
            return directory / "cache";
        default:
            return directory / "data";
        }
#elif USING_APPLE
        const std::filesystem::path library = "/Library";
        switch (inLocation) {
        case Location::CONFIG:
            return library / "Application Support" / name / "config";
        case Location::CACHE:
            return library / "Caches" / name;
        default:
            return library / "Application Support" / name / "data";
        }
#else
        // Programs in /usr keep these in /, there is no /usr/etc or /usr/var
        return (inRoot == "/usr" ? "/" : inRoot) / getRelativeName(inLocation);
#endif
    }

    [[nodiscard]] inline std::filesystem::path getMachineDirectory(const Location inLocation) {
        return getMachineDirectory(inLocation, getRoot());
    }

    // Whose directories the application uses if it doesn't say otherwise
    [[nodiscard]] inline Scope getDefaultScope() {
        return gBuildLayout.mLayout == Layout::SERVICE ? Scope::MACHINE : Scope::USER;
    }

    // The directory of inLocation. It ends in a separator, and might not exist yet
    [[nodiscard]] inline std::filesystem::path get(
        const Location inLocation, const Scope inScope = getDefaultScope()) {
        if (inLocation == Location::EXECUTABLE)
            return gExecutablePath;

        if (inLocation == Location::RESOURCES || gBuildLayout.mLayout == Layout::PORTABLE)
            return getRoot() / getRelativeName(inLocation) / "";

        return (inScope == Scope::MACHINE ? getMachineDirectory(inLocation) : getUserDirectory(inLocation)) / "";
    }

    // Every directory to read inLocation from, the most important first. Only a USER layout's config has more than one.
    [[nodiscard]] inline std::vector<std::filesystem::path> getSearchDirectories(const Location inLocation) {
        std::vector directories{get(inLocation)};
        if (inLocation == Location::CONFIG && gBuildLayout.mLayout == Layout::USER)
            directories.push_back(get(inLocation, Scope::MACHINE));
        return directories;
    }

    // The file to read for inName, which is the user's own before the machine's. Empty if there is none.
    [[nodiscard]] inline std::optional<std::filesystem::path> find(
        const Location inLocation, const std::filesystem::path& inName) {
        for (const auto& directory : getSearchDirectories(inLocation)) {
            if (std::error_code ec; std::filesystem::exists(directory / inName, ec)) {
                return directory / inName;
            }
        }
        return std::nullopt;
    }
}
