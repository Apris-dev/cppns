add_interface_package(conversions
        include/fast_float.h
        include/UTF.h
        include/Conversion.h
)

public_links(
        PROJECT cppns
        GROUP util
        PACKAGE core
)