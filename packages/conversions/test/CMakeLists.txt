add_package_test(ConversionTest
        ConversionTest.cpp
)

link_package_test(cppns-util)
link_package_test(cppns-string)

add_package_test(MemoryTest
        MemoryTest.cpp
)

link_package_test(cppns-util)