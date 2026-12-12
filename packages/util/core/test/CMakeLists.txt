add_package_test(ThreadedTest
        ThreadedTest.cpp
)

private_link(
        PROJECT cppns
        PACKAGE container
)
private_link(
        PROJECT cppns
        PACKAGE memory
)
