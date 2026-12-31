#pragma once

namespace Path {
    // Where an application keeps the files it writes, chosen with LAYOUT in define_project
    enum class Layout : uint8 {
        // Everything is in one directory, for programs that are unpacked and run from anywhere
        PORTABLE,
        // In the current user's directories, for installed applications and tools
        USER,
        // In the machine's directories, for services and daemons. Never needs a user's directories
        SERVICE
    };

    struct SLayout {
        Layout mLayout;

        // The project's name, which its directories outside of the root are named after
        const char* mName;

        // Relative to the root, see getRoot in Paths.h. Only a PORTABLE layout has mConfig, mData and mCache on every OS.
        // The others use them for the machine's directories on Linux (etc, var/lib and var/cache).
        const char* mResources;
        const char* mConfig;
        const char* mData;
        const char* mCache;
    };

    // The layout this binary was built with. CMake generates the definition (scripts/cppns/layout.cmake) and compiles
    // it into every executable and shared library that links cppns-util-core. Each has its own, so the shared libraries
    // of an application have to come from the same project as its executable to agree on where its files are.
    extern const SLayout gBuildLayout;
}
