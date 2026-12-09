block()
    add_interface_package(cppns-util
            include/ErrorHandling.h
            include/InitializerList.h
            include/Pair.h
            include/Threading.h
    )
endblock()

add_subdirectory(traits)
add_subdirectory(text)
add_subdirectory(conversions)