add_package_test(ThreadedTest
        ThreadedTest.cpp
)

link_to(PRIVATE
        PROJECT cppns
        PACKAGE container
)
link_to(PRIVATE
        PROJECT cppns
        PACKAGE memory
)
