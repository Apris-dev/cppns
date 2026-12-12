add_interface_package(core
        include/Cursor.h
        include/Store.h

        include/BinaryArchive.h
        include/StringArchive.h
        include/TextArchive.h

        include/Printer.h
)

public_link(
        PROJECT cppns
        GROUP util
        PACKAGE core
)

public_link(
        PROJECT cppns
        GROUP util
        PACKAGE conversions
)

public_link(
        PROJECT cppns
        GROUP util
        PACKAGE text
)