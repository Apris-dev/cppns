add_interface_package(cppns-conversions
        include/Conversion.h
        include/MemoryView.h
)

link_package(INTERFACE cppns-util)
link_package(INTERFACE cppns-container)