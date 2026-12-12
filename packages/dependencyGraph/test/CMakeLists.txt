add_package_test(Test
        Test.cpp
)

private_link(
        PROJECT cppns
        GROUP io
        PACKAGE archive
)

private_link(
        PROJECT cppns
        PACKAGE memory
)
private_link(
        PROJECT cppns
        PACKAGE container
)