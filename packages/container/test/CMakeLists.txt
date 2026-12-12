add_package_test(TestSequenced
        TestShared.h
        TestSequenced.cpp
)

private_link(
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
private_link(
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestAssociative
        TestShared.h
        TestAssociative.cpp
)

private_link(
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
private_link(
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestSelfAssociative
        TestShared.h
        TestSelfAssociative.cpp
)

private_link(
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
private_link(
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestItr
        TestItr.cpp
)