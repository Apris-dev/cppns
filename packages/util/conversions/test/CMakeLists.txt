add_package_test(ConversionTest
        ConversionTest.cpp
)

private_links(
        PROJECT cppns
        GROUP io
        PACKAGE core

        PROJECT cppns
        GROUP util
        PACKAGE text
)