include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# Cross-compiling requires gcc-mingw-w64-x86-64 and g++-mingw-w64-x86-64 on debian, add EMULATOR wine to run tests
cppns_toolchain(mingw x86_64
        TRIPLE x86_64-w64-mingw32
)
