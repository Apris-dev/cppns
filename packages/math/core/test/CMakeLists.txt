add_package_test(MathTest
        MathTest.cpp
)

private_links(
        PROJECT cppns
        GROUP io
        PACKAGE core
)

add_package_test(VecTest
        VecTest.cpp
)

add_package_test(MatTest
        MatTest.cpp
)

add_package_test(QuatTest
        QuatTest.cpp
)

add_package_test(TransformTest
        TransformTest.cpp
)

add_package_test(NumberTest
        NumberTest.cpp
)
