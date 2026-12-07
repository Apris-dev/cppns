include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires gcc-i686-linux-gnu, g++-i686-linux-gnu and qemu-user-binfmt on debian
cppns_toolchain(gcc i386
        TRIPLE i686-linux-gnu
        EMULATOR qemu-i386-static -L /usr/i386-linux-gnu
)
