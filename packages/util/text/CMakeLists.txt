add_interface_package(text
        include/String.h
)

public_link(
        PROJECT cppns
        GROUP util
        PACKAGE conversions
)
public_link(
        PROJECT cppns
        GROUP util
        PACKAGE traits
)