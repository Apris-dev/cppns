include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires qemu-user-binfmt and an i386 sysroot on debian
cppns_toolchain(clang i386
        TRIPLE i386-linux-gnu
        EMULATOR qemu-i386-static -L /usr/i386-linux-gnu
)
