include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires gcc-aarch64-linux-gnu, g++-aarch64-linux-gnu and qemu-user-binfmt on debian
cppns_toolchain(gcc aarch64
        TRIPLE aarch64-linux-gnu
        EMULATOR qemu-aarch64-static -L /usr/aarch64-linux-gnu
)
