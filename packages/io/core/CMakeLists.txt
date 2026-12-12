add_interface_package(core
        include/Cursor.h
        include/Store.h

        include/BinaryArchive.h
        include/StringArchive.h
        include/TextArchive.h

        include/Printer.h
)

public_links(
        PROJECT cppns
        GROUP util
        PACKAGE core

        PROJECT cppns
        GROUP util
        PACKAGE conversions

        PROJECT cppns
        GROUP util
        PACKAGE text
)