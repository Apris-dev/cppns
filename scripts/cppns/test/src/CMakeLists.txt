add_interface_package(Test)

add_package_test(Test Test.cpp)

# Nested groups
#link_to(
#        PROJECT cppns
#        GROUP util
#        GROUP core
#        PACKAGE etc
#)

# assumes current project
#link_to(
#        GROUP util
#        PACKAGE conversions
#)

# assumes current group, private link
#link_to(
#        PACKAGE conversions
#        PRIVATE
#)