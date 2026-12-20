macro(_cppns_toolchain_clang_cl HOST_ARCH TARGET_ARCH)
    if (NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
        message(FATAL_ERROR "cppns: clang-cl toolchains require a Windows host")
    endif ()

    # clang-cl parses MSVC-style flags and links the MSVC CRT/Windows SDK, but is still Clang underneath. Like cl.exe,
    # it targets whatever architecture the active Visual Studio developer environment was set up for.
    set(CMAKE_C_COMPILER clang-cl.exe)
    set(CMAKE_CXX_COMPILER clang-cl.exe)

    # With C++20 or newer, CMake scans every source for modules by running clang-scan-deps with the compile's flags,
    # including the /Yu /FI precompiled header options. Under clang-cl that scan rejects the PCH ("definition of macro
    # ... does not match definition in precompiled header"), so macros like USING_WINDOWS go missing and sources such
    # as PathArchive.h fall into their POSIX branch ("'unistd.h' file not found"). cppns doesn't use modules, so skip it.
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

    if (NOT "${HOST_ARCH}" STREQUAL "${TARGET_ARCH}")
        _cppns_windows_processor(${TARGET_ARCH} _CPPNS_WINDOWS_PROCESSOR)
        set(CMAKE_SYSTEM_NAME Windows)
        set(CMAKE_SYSTEM_PROCESSOR ${_CPPNS_WINDOWS_PROCESSOR})
    endif ()
endmacro()
