include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires qemu-user-binfmt and an armhf sysroot on debian
cppns_toolchain(clang arm
        TRIPLE arm-linux-gnueabihf
        EMULATOR qemu-arm-static -L /usr/arm-linux-gnu
)
