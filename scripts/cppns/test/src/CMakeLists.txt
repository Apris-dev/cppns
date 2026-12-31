add_interface_package(Test)
add_package_test(Test Test.cpp)

private_links(PROJECT cppns)

add_package_test(UserDirectoryTest UserDirectoryTest.cpp)

private_links(PROJECT cppns GROUP util PACKAGE core)
