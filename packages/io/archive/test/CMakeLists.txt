add_package_test(ArchTest
        ArchTest.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP io
)

add_package_test(IoTest
        IoTest.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP util
        PACKAGE core
)