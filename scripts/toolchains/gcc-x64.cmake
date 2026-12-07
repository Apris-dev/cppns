include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires gcc-x86-64-linux-gnu, g++-x86-64-linux-gnu and qemu-user-binfmt on debian
cppns_toolchain(gcc x86_64
        TRIPLE x86_64-linux-gnu
        EMULATOR qemu-x86_64-static -L /usr/x86_64-linux-gnu
)
