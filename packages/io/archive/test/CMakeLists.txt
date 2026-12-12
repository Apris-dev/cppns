add_package_test(ArchTest
        ArchTest.cpp
)

private_links(
        PROJECT cppns
        GROUP io
)

add_package_test(IoTest
        IoTest.cpp
)

private_links(
        PROJECT cppns
        GROUP util
        PACKAGE core
)