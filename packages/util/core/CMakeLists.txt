add_interface_package(core
        include/Env.h
        include/ErrorHandling.h
        include/InitializerList.h
        include/Layout.h
        include/Pair.h
        include/Paths.h
        include/Threading.h
)

# Everything that can include Paths.h needs to know the directory layout it was built with
_add_layout_source(cppns-util-core)
