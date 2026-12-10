add_interface_package(core
        include/Cursor.h
        include/Store.h

        include/BinaryArchive.h
        include/StringArchive.h
        include/TextArchive.h

        include/Printer.h
)

link_package(INTERFACE cppns-util-core)
link_package(INTERFACE cppns-util-conversions)
link_package(INTERFACE cppns-util-text)