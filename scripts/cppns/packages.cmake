include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

function(_generate_forwarding_includes TARGET_NAME)
    # Dont generate forwarding includes if
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (NOT ARE_FORWARDING_INCLUDES_ENABLED)
        return()
    endif ()

    # Get the current directory relative to the packages directory
    file(RELATIVE_PATH RELATIVE_DIR
            "${PACKAGE_SCOPE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    # Set the target's forwarding include dir to the overall directory
    set_target_properties(${TARGET_NAME} PROPERTIES FORWARDING_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}")

    # Make the forwarding includes directory for this directory
    get_project_scope(PROJECT)
    set(CURRENT_FORWARDING_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT}/${RELATIVE_DIR}")
    file(MAKE_DIRECTORY ${CURRENT_FORWARDING_INCLUDE_DIR})

    # Every forwarding header this package writes, so ones that stop being written can be pruned once all packages are added
    set(FORWARDING_INCLUDES "")

    # The forwarding headers written for actual headers, so they can be verified under the names other packages include them by
    set(FORWARDING_HEADERS "")

    # Write the forwarding includes to the generated directory, only touching a header's mtime if its content changed
    foreach(INCLUDE_DIR_ACTUAL ${ARGN})
        # Remove certain tags from the directory
        set(INCLUDE_DIR ${INCLUDE_DIR_ACTUAL})
        string(REGEX REPLACE "include/" "" INCLUDE_DIR "${INCLUDE_DIR}")
        string(REGEX REPLACE "src/" "" INCLUDE_DIR "${INCLUDE_DIR}")

        # The header should also have the direct location from where this package is defined
        set(FORWARDING_INCLUDE "${CURRENT_FORWARDING_INCLUDE_DIR}/${INCLUDE_DIR}")
        list(APPEND FORWARDING_INCLUDES "${FORWARDING_INCLUDE}")
        get_filename_component(FORWARDING_INCLUDE_DIR "${FORWARDING_INCLUDE}" DIRECTORY)
        file(MAKE_DIRECTORY "${FORWARDING_INCLUDE_DIR}")

        set(TEMP_FORWARDING_INCLUDE "${CMAKE_CURRENT_BINARY_DIR}/forwarding_include.tmp")

        # Relative to the forwarding header, so it resolves the same from Windows and WSL without the source tree on the include path
        file(RELATIVE_PATH FORWARDED_PATH "${FORWARDING_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/${INCLUDE_DIR_ACTUAL}")
        file(WRITE "${TEMP_FORWARDING_INCLUDE}" "#include \"${FORWARDED_PATH}\"")

        file(COPY_FILE "${TEMP_FORWARDING_INCLUDE}" "${FORWARDING_INCLUDE}" ONLY_IF_DIFFERENT)

        if (INCLUDE_DIR_ACTUAL MATCHES "\\.(h|hh|hpp|hxx)$")
            list(APPEND FORWARDING_HEADERS "${FORWARDING_INCLUDE}")
        endif ()
    endforeach()

    set_target_properties(${TARGET_NAME} PROPERTIES FORWARDING_HEADERS "${FORWARDING_HEADERS}")

    if (FORWARDING_INCLUDES)
        set_property(GLOBAL APPEND PROPERTY CPPNS_FORWARDING_INCLUDES_WRITTEN ${FORWARDING_INCLUDES})
    endif ()
endfunction()

# Makes cmake compile each header by itself to verify non-included headers compile
function(_add_header_verification TARGET_NAME)
    is_verifying_headers_enabled(IS_VERIFYING_HEADERS_ENABLED)
    if (NOT IS_VERIFYING_HEADERS_ENABLED)
        return()
    endif ()

    if (NOT CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
        project_message(WARNING "VERIFY_HEADERS requires cmake 3.24! Turn VERIFY_HEADERS off to suppress this warning.")
        return()
    endif ()

    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (ARE_FORWARDING_INCLUDES_ENABLED)
        # Use the forwarding includes
        get_target_property(HEADER_FILES ${TARGET_NAME} FORWARDING_HEADERS)
        get_target_property(BASE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)
    else ()
        set(BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
        set(HEADER_FILES "")
        foreach (HEADER IN LISTS ARGN)
            if (HEADER MATCHES "^include/.*\\.(h|hh|hpp|hxx)$")
                list(APPEND HEADER_FILES "${CMAKE_CURRENT_SOURCE_DIR}/${HEADER}")
            endif ()
        endforeach ()
    endif ()

    if (NOT HEADER_FILES)
        return()
    endif ()

    # The project enables C as well, and CMake can't tell a .h file is C++
    set_source_files_properties(${HEADER_FILES} PROPERTIES LANGUAGE CXX)

    # INTERFACE for interface packages, PUBLIC for the rest
    get_target_property(INCLUDE_SCOPE ${TARGET_NAME} PUBLIC_INCLUDE_SCOPE)
    target_sources(${TARGET_NAME} ${INCLUDE_SCOPE}
            FILE_SET HEADERS
            BASE_DIRS "${BASE_DIR}"
            FILES ${HEADER_FILES}
    )

    set_target_properties(${TARGET_NAME} PROPERTIES VERIFY_INTERFACE_HEADER_SETS ON)
endfunction()

# Function for creating packages
macro(_add_package_impl TARGET_NAME LIBRARY_TYPE)
    _ensure_project_scope("Package ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Package ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Package ${TARGET_NAME} already exists!")

    # A directory can hold several packages, each one ends the one before it
    end_package_scope()

    project_message(STATUS "Configuring ${LIBRARY_TYPE} Package: ${TARGET_NAME}")

    # Set the package of the current scope
    set_package_scope(${TARGET_NAME})

    # Create library with headers and sources
    add_library(${TARGET_NAME} ${LIBRARY_TYPE}
            ${ARGN}
    )

    # Generate forwarding includes, this allows headers to have a different include directory than what the filesystem shows
    _generate_forwarding_includes(${TARGET_NAME} ${ARGN})

    # This tells other libraries that this target has been linked downstream to enable cross-package compatibility without hard requirements
    string(REPLACE "-" "_" MACRO_NAME ${TARGET_NAME})
    string(TOUPPER ${MACRO_NAME} MACRO_NAME)
    target_compile_definitions(${TARGET_NAME} INTERFACE USING_${MACRO_NAME})

    # Link parent group with child package
    get_group_scope(PACKAGE_PARENT_GROUP)
    target_link_libraries(${PACKAGE_PARENT_GROUP} INTERFACE ${TARGET_NAME})
    set_target_properties(${TARGET_NAME} PROPERTIES PARENT_GROUP ${PACKAGE_PARENT_GROUP})

    # Add to list of project packages
    # Prepend to ensure that the lowest dependency is at the bottom
    get_project_scope(PACKAGE_PROJECT)
    set_property(TARGET ${PACKAGE_PROJECT}-settings APPEND PROPERTY PACKAGES ${TARGET_NAME})
endmacro()

function(add_interface_package TARGET_NAME)
    _ensure_group_scope("Package ${TARGET_NAME} cannot be created outside of a group!")

    get_group_scope(PARENT_GROUP)
    set(PACKAGE_TARGET ${PARENT_GROUP}-${TARGET_NAME})
    _add_package_impl(${PACKAGE_TARGET} INTERFACE ${ARGN})

    set_target_properties(${PACKAGE_TARGET} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "INTERFACE"
            PRIVATE_INCLUDE_SCOPE "INTERFACE"
    )

    # Set defaults for targets
    _set_target_defaults(${PACKAGE_TARGET} INTERFACE)

    _add_header_verification(${PACKAGE_TARGET} ${ARGN})

    # Include Headers for this package
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (ARE_FORWARDING_INCLUDES_ENABLED)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${PACKAGE_TARGET} FORWARDING_INCLUDE_DIR)

        target_include_directories(${PACKAGE_TARGET}
                INTERFACE
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
        )
    else ()
        target_include_directories(${PACKAGE_TARGET}
                INTERFACE
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        )
    endif ()
endfunction()

function(add_static_package TARGET_NAME)
    _ensure_group_scope("Package ${TARGET_NAME} cannot be created outside of a group!")

    get_group_scope(PARENT_GROUP)
    set(PACKAGE_TARGET ${PARENT_GROUP}-${TARGET_NAME})
    _add_package_impl(${PACKAGE_TARGET} STATIC ${ARGN})

    set_target_properties(${PACKAGE_TARGET} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    # Set defaults for targets
    _set_target_defaults(${PACKAGE_TARGET} PUBLIC)

    _add_header_verification(${PACKAGE_TARGET} ${ARGN})

    # Include Headers for this package
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (ARE_FORWARDING_INCLUDES_ENABLED)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${PACKAGE_TARGET} FORWARDING_INCLUDE_DIR)

        target_include_directories(${PACKAGE_TARGET}
                PUBLIC
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    else ()
        target_include_directories(${PACKAGE_TARGET}
                PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    endif ()
endfunction()

function(add_shared_package TARGET_NAME)
    _ensure_group_scope("Package ${TARGET_NAME} cannot be created outside of a group!")

    get_group_scope(PARENT_GROUP)
    set(PACKAGE_TARGET ${PARENT_GROUP}-${TARGET_NAME})
    _add_package_impl(${PACKAGE_TARGET} SHARED ${ARGN})

    set_target_properties(${PACKAGE_TARGET} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    # Set defaults for targets
    _set_target_defaults(${PACKAGE_TARGET} PUBLIC)

    _add_header_verification(${PACKAGE_TARGET} ${ARGN})

    # Include Headers for this package
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (ARE_FORWARDING_INCLUDES_ENABLED)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${PACKAGE_TARGET} FORWARDING_INCLUDE_DIR)

        target_include_directories(${PACKAGE_TARGET}
                PUBLIC
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    else ()
        target_include_directories(${PACKAGE_TARGET}
                PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
    endif ()
endfunction()

function(add_project_precompiled_package)
    get_project_scope(PROJECT)
    set(TARGET_NAME ${PROJECT}-pch)

    _ensure_project_scope("Precompiled Package ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Precompiled Package ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Precompiled Package ${TARGET_NAME} already exists!")

    _add_package_impl(${TARGET_NAME} INTERFACE ${ARGN})

    set_target_properties(${TARGET_NAME} PROPERTIES
            INTERFACE_INCLUDE_SCOPE "INTERFACE"
            PUBLIC_INCLUDE_SCOPE "INTERFACE"
            PRIVATE_INCLUDE_SCOPE "INTERFACE"
    )

    # Set defaults for targets
    _set_target_defaults(${TARGET_NAME} INTERFACE)

    # Include Headers for this package
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (ARE_FORWARDING_INCLUDES_ENABLED)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${PACKAGE_TARGET} FORWARDING_INCLUDE_DIR)

        target_include_directories(${PACKAGE_TARGET}
                INTERFACE
                "$<BUILD_INTERFACE:${CURRENT_FORWARDING_INCLUDE_DIR}>"
        )
    else ()
        target_include_directories(${PACKAGE_TARGET}
                INTERFACE
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        )
    endif ()
    #target_precompile_headers(${TARGET_NAME} INTERFACE ${ARGN})
endfunction()

# Create an executable for a package.
function(add_package_executable TARGET_NAME)
    _ensure_project_scope("Executable ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Executable ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Executable ${TARGET_NAME} already exists!")

    get_project_scope(PROJECT)

    # A directory can hold several packages, each one ends the one before it
    end_package_scope()

    project_message(STATUS "Configuring Executable: ${TARGET_NAME}")

    # Set the package of the current scope
    set_package_scope(${TARGET_NAME})

    _add_exec(${TARGET_NAME} ${ARGN})

    # Get Packages
    get_target_property(PROJECT_PACKAGES ${PROJECT}-settings PACKAGES)

    # Ensure all packages get compiled regardless of link status
    foreach (PACKAGE IN LISTS PROJECT_PACKAGES)
        add_dependencies(${TARGET_NAME} ${PACKAGE})
    endforeach ()

    # On an interface link, nothing links to an executable, so an INTERFACE link would only drop the dependency from the executable itself
    set_target_properties(${TARGET_NAME} PROPERTIES
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    # Set defaults for targets
    _set_target_defaults(${TARGET_NAME} PUBLIC)

    # Add to list of project packages
    # Prepend to ensure that the lowest dependency is at the bottom
    set_property(TARGET ${PROJECT}-settings APPEND PROPERTY PACKAGES ${TARGET_NAME})
endfunction()

# Quickly add an option with a message to a package
function(package_option OPTION_NAME OPTION_DESCRIPTION OPTION_DEFAULT)
    _ensure_package_scope("Attempted to create a package option while not in the scope of a package!")

    get_package_scope(PACKAGE_NAME)

    option(${OPTION_NAME} ${OPTION_DESCRIPTION} ${OPTION_DEFAULT})

    if(${OPTION_NAME})
        project_message(STATUS "${OPTION_NAME} Is On")
        get_package_scope(CURRENT_PACKAGE)
        target_compile_definitions(${CURRENT_PACKAGE} INTERFACE ${OPTION_NAME})
    endif()
endfunction()
