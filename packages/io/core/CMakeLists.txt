add_interface_package(core
        include/Cursor.h
        include/Store.h

        include/BinaryArchive.h
        include/StringArchive.h
        include/TextArchive.h

        include/Printer.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE core
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE conversions
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE text
)