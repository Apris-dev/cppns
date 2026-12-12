add_package_test(ConversionTest
        ConversionTest.cpp
)

private_link(
        PROJECT cppns
        GROUP io
        PACKAGE core
)

private_link(
        PROJECT cppns
        GROUP util
        PACKAGE text
)
