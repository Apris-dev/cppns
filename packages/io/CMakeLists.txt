add_subdirectory(core)

add_interface_package(cppns-io
        include/archive/HashArchive.h
        include/archive/FileArchive.h
        include/archive/PathArchive.h
        include/archive/MemoryArchive.h
        include/archive/Printer.h
)

link_package(INTERFACE cppns-io-core)
link_package(INTERFACE cppns-container)