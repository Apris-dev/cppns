add_interface_package(archive
        include/HashArchive.h
        include/FileArchive.h
        include/PathArchive.h
        include/MemoryArchive.h
)

public_links(
        PROJECT cppns
        GROUP io
        PACKAGE core

        PROJECT cppns
        GROUP math
        PACKAGE core

        PROJECT cppns
        PACKAGE container
)