add_package_test(ArchTest
        ArchTest.cpp
)

link_package_test(cppns-io)
link_package_test(cppns-io-core)

add_package_test(IoTest
        IoTest.cpp
)

link_package_test(cppns-util)