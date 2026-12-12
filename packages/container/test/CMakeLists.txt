add_package_test(TestSequenced
        TestShared.h
        TestSequenced.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
link_to(PRIVATE
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestAssociative
        TestShared.h
        TestAssociative.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
link_to(PRIVATE
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestSelfAssociative
        TestShared.h
        TestSelfAssociative.cpp
)

link_to(PRIVATE
        PROJECT cppns
        GROUP io
        PACKAGE archive
)
link_to(PRIVATE
        PROJECT cppns
        PACKAGE memory
)

add_package_test(TestItr
        TestItr.cpp
)