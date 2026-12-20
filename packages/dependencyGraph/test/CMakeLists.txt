add_package_test(Test
        Test.cpp
)

private_links(
        PROJECT cppns
        GROUP io
        PACKAGE archive

        PROJECT cppns
        PACKAGE memory

        PROJECT cppns
        PACKAGE container
)