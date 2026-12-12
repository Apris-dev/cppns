add_package_test(ConversionTest
        ConversionTest.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP io
        PACKAGE core
)

link_to(PRIVATE
        PROJECT cppns
        GROUP util
        PACKAGE text
)
