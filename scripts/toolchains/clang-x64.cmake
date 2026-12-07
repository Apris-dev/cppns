include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires qemu-user-binfmt and an x86_64 sysroot on debian
cppns_toolchain(clang x86_64
        TRIPLE x86_64-linux-gnu
        EMULATOR qemu-x86_64-static -L /usr/x86_64-linux-gnu
)
