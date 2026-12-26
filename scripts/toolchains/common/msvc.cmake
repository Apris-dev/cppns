macro(_cppns_toolchain_msvc HOST_ARCH TARGET_ARCH)
    if (NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
        message(FATAL_ERROR "cppns: MSVC toolchains require a Windows host")
    endif ()

    # cl.exe targets whatever architecture the active Visual Studio developer environment was set up for
    set(CMAKE_C_COMPILER cl.exe)
    set(CMAKE_CXX_COMPILER cl.exe)

    # x64 and ARM64 Windows run x86 by themselves, and ARM64 Windows also runs x64
    if ("${TARGET_ARCH}" STREQUAL "i386" OR ("${HOST_ARCH}" STREQUAL "aarch64" AND "${TARGET_ARCH}" STREQUAL "x86_64"))
        set(CPPNS_HOST_CAN_RUN_TARGET TRUE)
    endif ()

    # Windows runs x86 on x64 and x86/x64 on ARM64 by itself, so MSVC builds never set an emulator
    if (NOT "${HOST_ARCH}" STREQUAL "${TARGET_ARCH}")
        _cppns_windows_processor(${TARGET_ARCH} _CPPNS_WINDOWS_PROCESSOR)
        set(CMAKE_SYSTEM_NAME Windows)
        set(CMAKE_SYSTEM_PROCESSOR ${_CPPNS_WINDOWS_PROCESSOR})
    endif ()
endmacro()
