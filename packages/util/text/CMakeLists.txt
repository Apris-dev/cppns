add_interface_package(text
        include/String.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE conversions
)
link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE traits
)