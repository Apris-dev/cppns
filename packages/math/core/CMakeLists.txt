add_interface_package(core
        include/Number.h
        include/Math.h
        include/Vec.h
        include/Mat.h
        include/Quat.h
        include/Transform.h
)

public_links(
        PROJECT cppns
        GROUP util
        PACKAGE core

        PROJECT cppns
        GROUP util
        PACKAGE traits
)
