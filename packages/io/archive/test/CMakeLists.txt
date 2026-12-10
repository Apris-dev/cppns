add_package_test(ArchTest
        ArchTest.cpp
)

link_package_test(cppns-io-core)
link_package_test(cppns-io-archive)

add_package_test(IoTest
        IoTest.cpp
)

link_package_test(cppns-util-core)