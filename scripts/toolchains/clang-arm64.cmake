include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires qemu-user-binfmt and an aarch64 sysroot on debian
cppns_toolchain(clang aarch64
        TRIPLE aarch64-linux-gnu
        EMULATOR qemu-aarch64-static -L /usr/aarch64-linux-gnu
)
