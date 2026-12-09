include(${CMAKE_CURRENT_LIST_DIR}/assert.cmake)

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
            PACKAGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}
    )

    # Set CXX feature version
    target_compile_features(${TARGET_NAME} INTERFACE cxx_std_${CXX_VERSION})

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
    if (NOT CPPNS_VERIFY_HEADERS)
        return()
    endif ()

    if (USE_FORWARDING_INCLUDES)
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