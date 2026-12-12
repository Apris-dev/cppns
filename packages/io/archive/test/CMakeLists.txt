add_package_test(ArchTest
        ArchTest.cpp
)

private_link(
        PROJECT cppns
        GROUP io
)

add_package_test(IoTest
        IoTest.cpp
)

private_link(
        PROJECT cppns
        GROUP util
        PACKAGE core
)