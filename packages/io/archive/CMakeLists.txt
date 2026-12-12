add_interface_package(archive
        include/HashArchive.h
        include/FileArchive.h
        include/PathArchive.h
        include/MemoryArchive.h
)

public_link(
        PROJECT cppns
        GROUP io
        PACKAGE core
)

public_link(
        PROJECT cppns
        PACKAGE container
)