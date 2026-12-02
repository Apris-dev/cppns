# The bootstrapper gives package executables the ability to dynamically load all dlls before launching
if (${CPPNS_TEST})
    if (NOT CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND CMAKE_SYSTEM_NAME MATCHES "Windows")
        message(STATUS "cppns: Bootstrapper is disabled on MinGW by default when testing.")
        option(USE_BOOTSTRAPPER "" OFF)
    else ()
        option(USE_BOOTSTRAPPER "" ON)
    endif ()
else ()
    option(USE_BOOTSTRAPPER "" ON)
endif ()

option(USE_FORWARDING_INCLUDES "" ON)

function(define_project
        PROJECT_NAME
        CXX_VERSION
)
    # Keep Packages as child of target, cppns is project do some other stuff like versioning and CXX version etc here
    # CXX VS C Project

    # Create a library using this project
    # This library has no code and links all other packges in the project to it
    add_library(${PROJECT_NAME}-settings INTERFACE)

    # Set properties of project library
    set_target_properties(${PROJECT_NAME}-settings PROPERTIES PACKAGES "")

    # Set CXX Version
    set_target_properties(${PROJECT_NAME}-settings PROPERTIES
            CXX_STANDARD ${CXX_VERSION}
            CXX_STANDARD_REQUIRED ON
    )

    message(STATUS "${PROJECT_NAME}: Using compiler ${CMAKE_CXX_COMPILER_ID} on ${CMAKE_SYSTEM}!")

    message(STATUS "cppns: Compiling for ${CMAKE_SYSTEM_PROCESSOR} on host ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    message(STATUS "cppns: Is Cross-Compiling: ${CMAKE_CROSSCOMPILING}")

    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
    add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

    # Set the project of the current scope
    set(CURRENT_SCOPE_PROJECT ${PROJECT_NAME} PARENT_SCOPE)
    
    if(USE_FORWARDING_INCLUDES)
        message(STATUS "cppns: Forwarding Includes are ENABLED on project ${TARGET_NAME}")
    endif()
endfunction()

function(_ensure_project_scope)
    # Ensure we are in project scope
    if (NOT DEFINED CURRENT_SCOPE_PROJECT)
        message(FATAL_ERROR "${MESSAGE}")
    endif ()
endfunction()

function(project_message MESSAGE)
    if (ARGC GREATER 1)
        set(TYPE ${MESSAGE})
        set(MESSAGE ${ARGV1})
    else ()
        set(TYPE STATUS)
    endif ()
    _ensure_project_scope("Cannot print project message outside of project scope")
    message(${TYPE} "${CURRENT_SCOPE_PROJECT}: ${MESSAGE}")
endfunction()

function(_ensure_package_scope MESSAGE)
    # Ensure we are in package scope
    if (NOT DEFINED CURRENT_SCOPE_PACKAGE)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_not_package_scope MESSAGE)
    # Ensure we are in package scope
    if (DEFINED CURRENT_SCOPE_PACKAGE)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(package_message MESSAGE)
    if (ARGC GREATER 1)
        set(TYPE ${MESSAGE})
        set(MESSAGE ${ARGV1})
    else ()
        set(TYPE STATUS)
    endif ()
    _ensure_package_scope("Cannot print package message outside of package scope")
    message(${TYPE} "${CURRENT_SCOPE_PROJECT} - ${CURRENT_SCOPE_PACKAGE}: ${MESSAGE}")
endfunction()

function(_ensure_test_scope MESSAGE)
    # Ensure we are in test scope
    if (NOT DEFINED CURRENT_SCOPE_TEST)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_package LIBRARY_NAME MESSAGE)
    # Get Packages
    get_target_property(PROJECT_PACKAGES ${CURRENT_SCOPE_PROJECT}-settings PACKAGES)

    # Ensure target package is part of the same project
    if (NOT ${LIBRARY_NAME} IN_LIST PROJECT_PACKAGES)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_not_package LIBRARY_NAME MESSAGE)
    # Get Packages
    get_target_property(PROJECT_PACKAGES ${CURRENT_SCOPE_PROJECT}-settings PACKAGES)

    # Ensure target package is part of the same project
    if (${LIBRARY_NAME} IN_LIST PROJECT_PACKAGES)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

# Set target properties and other sorts of variables
macro (_set_target_defaults TARGET_NAME)
    # Ensure target is using CXX
    set_property(TARGET ${TARGET_NAME} PROPERTY LINKER_LANGUAGE CXX)

    # Get cpp version from project and set target properties
    get_target_property(CXX_VERSION ${CURRENT_SCOPE_PROJECT}-settings CXX_STANDARD)

    # Set default presets to hidden for MSVC-like behavior
    set_target_properties(${TARGET_NAME} PROPERTIES
            CXX_VISIBILITY_PRESET hidden
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN YES
            CXX_STANDARD ${CXX_VERSION}
            CXX_STANDARD_REQUIRED ON
    )

    # Add precompiled headers from project pch if exists
    if (TARGET ${CURRENT_SCOPE_PROJECT}-pch AND (NOT ${TARGET_NAME} MATCHES ${CURRENT_SCOPE_PROJECT}-pch))
        target_link_libraries(${TARGET_NAME} INTERFACE ${CURRENT_SCOPE_PROJECT}-pch)
    endif ()

    # This tells other libraries that this target has been linked downstream to enable cross-package compatibility without hard requirements
    string(TOUPPER ${CURRENT_SCOPE_PROJECT} UPPER_PROJECT_NAME)
    target_compile_definitions(${TARGET_NAME} INTERFACE USING_${UPPER_PROJECT_NAME})

    # If config is using the predefined cmake 'Debug' type, add a definition USING_DEBUG
    target_compile_definitions(${TARGET_NAME} INTERFACE
            $<$<CONFIG:Debug>:USING_DEBUG>
    )

    # Get the top level source directory, can be used to determine the executable directory from a build environment

    set(DEBUG_ROOT_DIR ${CMAKE_SOURCE_DIR})
    set(DEBUG_BINARY_ROOT_DIR ${CMAKE_BINARY_DIR})
    if (${CMAKE_SYSTEM_NAME} MATCHES "Windows")
        string(REPLACE "/" "\\\\" DEBUG_ROOT_DIR "${DEBUG_ROOT_DIR}")
        string(REPLACE "/" "\\\\" DEBUG_BINARY_ROOT_DIR "${DEBUG_BINARY_ROOT_DIR}")
    endif()
    target_compile_definitions(${TARGET_NAME} INTERFACE DEBUG_ROOT_DIR="${DEBUG_ROOT_DIR}")

    # Get the top level binary directory, can be used to determine the where the binary is and where the source is.
    target_compile_definitions(${TARGET_NAME} INTERFACE DEBUG_BINARY_ROOT_DIR="${DEBUG_BINARY_ROOT_DIR}")

    if (DEFINED CMAKE_CROSSCOMPILING_EMULATOR)
        target_compile_definitions(${TARGET_NAME} INTERFACE IS_EMULATED=1)
    else ()
        target_compile_definitions(${TARGET_NAME} INTERFACE IS_EMULATED=0)
    endif ()
endmacro()

function(_generate_forwarding_includes TARGET_NAME)
    # Dont generate forwarding includes if
    if (NOT USE_FORWARDING_INCLUDES)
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
    set(CURRENT_FORWARDING_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/${CURRENT_SCOPE_PROJECT}/${RELATIVE_DIR}")
    file(MAKE_DIRECTORY ${CURRENT_FORWARDING_INCLUDE_DIR})

    # Track which forwarding headers should exist after this call, so stale ones (renamed/removed sources) can be pruned
    set(EXPECTED_HEADER_DIRS "")

    # Write the forwarding includes to the generated directory, only touching a header's mtime if its content changed
    foreach(HEADER_ACTUAL_DIR ${ARGN})
        # Remove certain tags from the directory
        set(HEADER_DIR ${HEADER_ACTUAL_DIR})
        string(REGEX REPLACE "include/" "" HEADER_DIR "${HEADER_DIR}")
        string(REGEX REPLACE "src/" "" HEADER_DIR "${HEADER_DIR}")

        list(APPEND EXPECTED_HEADER_DIRS "${HEADER_DIR}")

        # The header should also have the direct location from where this package is defined
        set(FORWARDING_HEADER "${CURRENT_FORWARDING_INCLUDE_DIR}/${HEADER_DIR}")
        get_filename_component(FORWARDING_HEADER_DIR "${FORWARDING_HEADER}" DIRECTORY)
        file(MAKE_DIRECTORY "${FORWARDING_HEADER_DIR}")

        set(TEMP_FORWARDING_HEADER "${CMAKE_CURRENT_BINARY_DIR}/forwarding_include.tmp")
        file(WRITE "${TEMP_FORWARDING_HEADER}" "#include \"${RELATIVE_DIR}/${HEADER_ACTUAL_DIR}\"")
        file(COPY_FILE "${TEMP_FORWARDING_HEADER}" "${FORWARDING_HEADER}" ONLY_IF_DIFFERENT)
    endforeach()

    # Remove any previously generated forwarding headers that no longer correspond to a current source/header
    file(GLOB_RECURSE EXISTING_FORWARDING_HEADERS
            LIST_DIRECTORIES false
            RELATIVE "${CURRENT_FORWARDING_INCLUDE_DIR}"
            "${CURRENT_FORWARDING_INCLUDE_DIR}/*"
    )
    foreach(EXISTING_HEADER ${EXISTING_FORWARDING_HEADERS})
        if (NOT EXISTING_HEADER IN_LIST EXPECTED_HEADER_DIRS)
            file(REMOVE "${CURRENT_FORWARDING_INCLUDE_DIR}/${EXISTING_HEADER}")
        endif ()
    endforeach()
endfunction()

# Function for creating packages
macro(_add_package_impl TARGET_NAME LIBRARY_TYPE)
    _ensure_project_scope("Package ${TARGET_NAME} was not created in the scope of a project!")
    _ensure_not_package_scope("Package ${TARGET_NAME} was created in the scope of another package!")
    _ensure_is_not_package(${TARGET_NAME} "Package ${TARGET_NAME} already exists!")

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

    # Set defaults for targets
    _set_target_defaults(${TARGET_NAME})

    # Add to list of project packages
    # Prepend to ensure that the lowest dependency is at the bottom
    set_property(TARGET ${CURRENT_SCOPE_PROJECT}-settings APPEND PROPERTY PACKAGES ${TARGET_NAME})

    # Set the package of the current scope
    set(CURRENT_SCOPE_PACKAGE ${TARGET_NAME} PARENT_SCOPE)
endmacro()

function(add_interface_package TARGET_NAME)
    _add_package_impl(${TARGET_NAME} INTERFACE ${ARGN})

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
            INTERFACE
                "$<BUILD_INTERFACE:${PACKAGE_SCOPE_DIR}>"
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

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
            PUBLIC
                "$<BUILD_INTERFACE:${PACKAGE_SCOPE_DIR}>"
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

    # Include Headers for this package
    if (USE_FORWARDING_INCLUDES)
        get_target_property(CURRENT_FORWARDING_INCLUDE_DIR ${TARGET_NAME} FORWARDING_INCLUDE_DIR)

        target_include_directories(${TARGET_NAME}
            PUBLIC
                "$<BUILD_INTERFACE:${PACKAGE_SCOPE_DIR}>"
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

function(_add_exec TARGET_NAME)
    # MinGW doesn't export symbols from executables even with ENABLE_EXPORTS set to ON, it is unsupported
    if (USE_BOOTSTRAPPER)
        message(STATUS "cppns: Bootstrapper is ENABLED on project ${TARGET_NAME}")
        if (NOT CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND CMAKE_SYSTEM_NAME MATCHES "Windows")
            project_message(WARNING "Cannot use Bootstrapper with MinGW, either use MSVC or disable the bootstrapper in the future")
        else ()
            # Create the bootstrapper for the executable
            configure_file(
                    ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Bootstrapper.cpp.in
                    ${CMAKE_BINARY_DIR}/Bootstrapper.cpp
                    @ONLY
            )

            # Add exec with bootstrapper
            add_executable(${TARGET_NAME}
                    ${ARGN}
                    ${CMAKE_BINARY_DIR}/Bootstrapper.cpp
            )
            set_property(TARGET ${TARGET_NAME} PROPERTY
                    ENABLE_EXPORTS ON
            )

            # Tell the project we are using the bootstrapper, especially useful when testing
            target_compile_definitions(${TARGET_NAME} PRIVATE USING_BOOTSTRAPPER)
        endif ()
    else ()
        message(STATUS "cppns: Bootstrapper is DISABLED on project ${TARGET_NAME}")
    endif ()

    # If target was not created above, make a simple executable
    if (NOT TARGET ${TARGET_NAME})
        # Add exec with original files
        add_executable(${TARGET_NAME}
                ${ARGN}
        )
    endif ()

    # Tell user this target is using an emulator
    if (CMAKE_CROSSCOMPILING AND DEFINED CMAKE_CROSSCOMPILING_EMULATOR)
        message(STATUS "cppns: Executable ${TARGET_NAME} is using an emulator (${CMAKE_CROSSCOMPILING_EMULATOR})!")
    endif ()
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

    # Set the package of the current scope
    set(CURRENT_SCOPE_PACKAGE ${TARGET_NAME} PARENT_SCOPE)
endfunction()

# Quickly link two packages together with safety
function(link_package LINK_LIBRARY_TYPE LINK_LIBRARY_NAME)
    _ensure_package_scope("Attempted to link package while not in the scope of a package!")
    #_ensure_is_package(${LINK_LIBRARY_NAME} "Cannot link ${CURRENT_SCOPE_PACKAGE} to ${LINK_LIBRARY_NAME}, Package ${LINK_LIBRARY_NAME} does not exist!")

    target_link_libraries(${CURRENT_SCOPE_PACKAGE} ${LINK_LIBRARY_TYPE} ${LINK_LIBRARY_NAME})
endfunction()

# Quickly adds a test for packages
function(add_package_test TEST_NAME)
    _ensure_package_scope("Tried to add test ${TEST_NAME} while not inside package scope.")

    # Add test as executable and link to package
    _add_exec(${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} ${ARGN})
    target_link_libraries(${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} ${CURRENT_SCOPE_PACKAGE})

    # Add CTest
    add_test(NAME ${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} COMMAND ${CURRENT_SCOPE_PACKAGE}-${TEST_NAME})

    # Set the test of the current scope
    set(CURRENT_SCOPE_TEST ${TEST_NAME} PARENT_SCOPE)
endfunction()

# Quickly link a test to another package
function(link_package_test LIBRARY_NAME)
    _ensure_test_scope("Tried to link test to library ${LIBRARY_NAME} while not inside test scope.")
    _ensure_is_package(${LIBRARY_NAME} "Cannot link test ${CURRENT_SCOPE_TEST} to ${LIBRARY_NAME}, Package ${LIBRARY_NAME} does not exist!")

    target_link_libraries(${CURRENT_SCOPE_PACKAGE}-${CURRENT_SCOPE_TEST} ${LIBRARY_NAME})

    # Add test directory of the target package as an include directory
    if (EXISTS "${CMAKE_SOURCE_DIR}/packages/${LIBRARY_NAME}/test")
        target_include_directories(${CURRENT_SCOPE_PACKAGE}-${CURRENT_SCOPE_TEST} PRIVATE "${CMAKE_SOURCE_DIR}/packages/${LIBRARY_NAME}/test")
    endif()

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