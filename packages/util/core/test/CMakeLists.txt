add_package_test(ThreadedTest
        ThreadedTest.cpp
)

private_links(
        PROJECT cppns
        PACKAGE container

        PROJECT cppns
        PACKAGE memory
)

add_package_test(SwapTest
        SwapTest.cpp
)

private_links(
        PROJECT cppns
        GROUP io
        PACKAGE core
)