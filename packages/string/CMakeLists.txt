add_interface_package(cppns-string
        include/String.h
)

link_package(INTERFACE cppns-util)
link_package(INTERFACE cppns-io-core)
link_package(INTERFACE cppns-container)
link_package(INTERFACE cppns-conversions)