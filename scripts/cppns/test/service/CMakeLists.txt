add_interface_package(Test)
add_package_test(ServiceDirectoryTest ServiceDirectoryTest.cpp)

private_links(PROJECT cppns GROUP util PACKAGE core)
