add_package_test(Test
        Test.cpp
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
link_to(PRIVATE
        PROJECT cppns
        PACKAGE container
)