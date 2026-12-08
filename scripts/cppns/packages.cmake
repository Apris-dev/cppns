include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

function(add_interface_package TARGET_NAME)
    _add_package_impl(${TARGET_NAME} INTERFACE ${ARGN})

    # Interfaces can't have private includes
    set_target_properties(${TARGET_NAME} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "INTERFACE"
            PRIVATE_INCLUDE_SCOPE "INTERFACE"
    )

    _add_header_verification(${TARGET_NAME} ${ARGN})

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
                INTERFACE
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
        )
    else ()
        target_include_directories(${TARGET_NAME}
                INTERFACE
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        )
    endif ()
endfunction()

function(add_static_package TARGET_NAME)
    _add_package_impl(${TARGET_NAME} STATIC ${ARGN})

    set_target_properties(${TARGET_NAME} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    _add_header_verification(${TARGET_NAME} ${ARGN})

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
                PUBLIC
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    else ()
        target_include_directories(${TARGET_NAME}
                PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    endif ()
endfunction()

function(add_shared_package TARGET_NAME)
    _add_package_impl(${TARGET_NAME} SHARED ${ARGN})

    set_target_properties(${TARGET_NAME} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    _add_header_verification(${TARGET_NAME} ${ARGN})

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
                PUBLIC
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    else ()
        target_include_directories(${TARGET_NAME}
                PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    endif ()
endfunction()

function(add_project_precompiled_package)
    set(TARGET_NAME ${CURRENT_SCOPE_PROJECT}-pch)

    _ensure_project_scope("Precompiled Package ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Precompiled Package ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Precompiled Package ${TARGET_NAME} already exists!")

    _add_package_impl(${TARGET_NAME} INTERFACE)
    target_precompile_headers(${TARGET_NAME} INTERFACE ${ARGN})
endfunction()

# Create an executable for a package.
function(add_package_executable TARGET_NAME)
    _ensure_project_scope("Executable ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Executable ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Executable ${TARGET_NAME} already exists!")

    _add_exec(${TARGET_NAME} ${ARGN})

    # Get Packages
    get_target_property(PROJECT_PACKAGES ${CURRENT_SCOPE_PROJECT}-settings PACKAGES)

    # Ensure all packages get compiled regardless of link status
    foreach (PACKAGE IN LISTS PROJECT_PACKAGES)
        add_dependencies(${TARGET_NAME} ${PACKAGE})
    endforeach ()

    # Set defaults for targets
    _set_target_defaults(${TARGET_NAME})

    # Add to list of project packages
    # Prepend to ensure that the lowest dependency is at the bottom
    set_property(TARGET ${CURRENT_SCOPE_PROJECT}-settings APPEND PROPERTY PACKAGES ${TARGET_NAME})

    # On an interface link, nothing links to an executable, so an INTERFACE link would only drop the dependency from the executable itself
    set_target_properties(${TARGET_NAME} PROPERTIES
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    # Set the package of the current scope
    set(CURRENT_SCOPE_PACKAGE ${TARGET_NAME} PARENT_SCOPE)
endfunction()

# Quickly link two packages together with safety
function(link_package LINK_LIBRARY_TYPE LINK_LIBRARY_NAME)
    _ensure_package_scope("Attempted to link package while not in the scope of a package!")
    #_ensure_is_package(${LINK_LIBRARY_NAME} "Cannot link ${CURRENT_SCOPE_PACKAGE} to ${LINK_LIBRARY_NAME}, Package ${LINK_LIBRARY_NAME} does not exist!")

    # The supported include scopes by the package, always "INTERFACE" for interfaces
    get_target_property(INCLUDE_SCOPE ${CURRENT_SCOPE_PACKAGE} "${LINK_LIBRARY_TYPE}_INCLUDE_SCOPE")

    # Unset for link types the package doesn't support, like INTERFACE on an executable, or a misspelled type
    if (NOT INCLUDE_SCOPE)
        package_message(FATAL_ERROR "Cannot link ${LINK_LIBRARY_NAME} as ${LINK_LIBRARY_TYPE}, ${CURRENT_SCOPE_PACKAGE} doesn't support that link type!")
    endif ()

    target_link_libraries(${CURRENT_SCOPE_PACKAGE} ${INCLUDE_SCOPE} ${LINK_LIBRARY_NAME})
endfunction()

# Quickly add an option with a message to a package
function(package_option OPTION_NAME OPTION_DESCRIPTION OPTION_DEFAULT)
    _ensure_package_scope("Attempted to create a package option while not in the scope of a package!")

    option(${OPTION_NAME} ${OPTION_DESCRIPTION} ${OPTION_DEFAULT})

    if(${OPTION_NAME})
        package_message(STATUS "${OPTION_NAME} Is On")
        target_compile_definitions(${CURRENT_SCOPE_PACKAGE} INTERFACE ${OPTION_NAME})
    endif()
endfunction()