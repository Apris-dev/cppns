add_interface_package(archive
        include/HashArchive.h
        include/FileArchive.h
        include/PathArchive.h
        include/MemoryArchive.h
)

link_package(INTERFACE cppns-io-core)
link_package(INTERFACE cppns-container)