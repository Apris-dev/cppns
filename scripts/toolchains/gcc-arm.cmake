include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires gcc-arm-linux-gnueabihf, g++-arm-linux-gnueabihf and qemu-user-binfmt on debian
cppns_toolchain(gcc arm
        TRIPLE arm-linux-gnueabihf
        EMULATOR qemu-arm-static -L /usr/arm-linux-gnu
)
