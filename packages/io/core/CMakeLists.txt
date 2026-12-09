add_interface_package(cppns-io-core
        include/Cursor.h
        include/Store.h

        include/BinaryArchive.h
        include/StringArchive.h
        include/TextArchive.h

        include/Printer.h
)

link_package(INTERFACE cppns-util)
link_package(INTERFACE cppns-util-conversions)
link_package(INTERFACE cppns-util-text)