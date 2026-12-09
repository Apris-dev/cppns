macro(_cppns_toolchain_macos TARGET_ARCH)
    set(CMAKE_C_COMPILER clang)
    set(CMAKE_CXX_COMPILER clang++)

    # Mac does not have a binary emulator, so always try to run native
    if ("${TARGET_ARCH}" STREQUAL "aarch64")
        set(CMAKE_OSX_ARCHITECTURES arm64)
    elseif ("${TARGET_ARCH}" STREQUAL "x86_64")
        set(CMAKE_OSX_ARCHITECTURES x86_64)
    else ()
        message(FATAL_ERROR "cppns: Target architecture ${TARGET_ARCH} is not supported on macOS")
    endif ()
endmacro()
