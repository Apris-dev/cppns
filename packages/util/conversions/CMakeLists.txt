add_interface_package(conversions
        include/fast_float.h
        include/UTF.h
        include/Conversion.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE core
)