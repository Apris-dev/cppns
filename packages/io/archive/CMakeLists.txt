add_interface_package(archive
        include/HashArchive.h
        include/FileArchive.h
        include/PathArchive.h
        include/MemoryArchive.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP io
        PACKAGE core
)

link_to(INTERFACE
        PROJECT cppns
        PACKAGE container
)