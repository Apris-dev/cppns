include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/assert.cmake)

# Sets OUT_SUPPORTED to whether the bootstrapper can work with this compiler and platform.
function(_is_bootstrapper_supported OUT_SUPPORTED)
    # MinGW doesn't export symbols from executables, so it can't be used there.
    if (CMAKE_SYSTEM_NAME MATCHES "Windows" AND NOT CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        set(${OUT_SUPPORTED} FALSE PARENT_SCOPE)
    else ()
        set(${OUT_SUPPORTED} TRUE PARENT_SCOPE)
    endif ()
endfunction()

# Set target properties and other sorts of variables
macro (_set_target_defaults TARGET_NAME INCLUDE_SCOPE)
    # Get cpp version from project and set target properties
    get_project_scope(DEFAULTS_PROJECT)
    get_target_property(CXX_VERSION ${DEFAULTS_PROJECT}-settings CXX_STANDARD)

    set_target_properties(${TARGET_NAME} PROPERTIES
            # Set default presets to hidden for MSVC-like behavior
            CXX_VISIBILITY_PRESET hidden
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN YES

            # Set CXX and CXX Standards
            LINKER_LANGUAGE CXX
            CXX_STANDARD ${CXX_VERSION}
            CXX_STANDARD_REQUIRED ON

            # Set the directory of the current package
            PACKAGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}
            LINKS ""
    )

    # Set CXX feature version
    # This requires anything that links to this target to have at least CXX_VERSION
    target_compile_features(${TARGET_NAME} INTERFACE cxx_std_${CXX_VERSION})

    # The cppns-pch has necessities required for all projects, so it should always be included
    if (NOT TARGET cppns-pch)
        project_message(FATAL_ERROR "Cannot find cppns pch, is cppns included?")
    endif ()

    if (NOT ${TARGET_NAME} STREQUAL cppns-pch)
        target_link_libraries(${TARGET_NAME} ${INCLUDE_SCOPE} cppns-pch)
    endif ()

    target_link_libraries(${TARGET_NAME} ${INCLUDE_SCOPE} cppns-cpu-level)

    # Add precompiled headers from project pch if exists
    if (TARGET ${DEFAULTS_PROJECT}-pch AND (NOT ${TARGET_NAME} STREQUAL ${DEFAULTS_PROJECT}-pch))
        target_link_libraries(${TARGET_NAME} ${INCLUDE_SCOPE} ${DEFAULTS_PROJECT}-pch)
    endif ()

    # This tells other libraries that this target has been linked downstream to enable cross-package compatibility without hard requirements
    string(REPLACE "-" "_" MACRO_NAME ${DEFAULTS_PROJECT})
    string(TOUPPER ${MACRO_NAME} MACRO_NAME)
    target_compile_definitions(${TARGET_NAME} INTERFACE USING_${MACRO_NAME})

    # If config is using the predefined cmake 'Debug' type, add a definition USING_DEBUG
    target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE}
            $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:USING_DEBUG>
    )

    # Get the top level source directory, can be used to determine the executable directory from a build environment
    set(DEBUG_ROOT_DIR ${CMAKE_SOURCE_DIR})
    set(DEBUG_BINARY_ROOT_DIR ${CMAKE_BINARY_DIR})
    if (${CMAKE_SYSTEM_NAME} MATCHES "Windows")
        string(REPLACE "/" "\\\\" DEBUG_ROOT_DIR "${DEBUG_ROOT_DIR}")
        string(REPLACE "/" "\\\\" DEBUG_BINARY_ROOT_DIR "${DEBUG_BINARY_ROOT_DIR}")
    endif()
    target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} DEBUG_ROOT_DIR="${DEBUG_ROOT_DIR}")

    # Get the top level binary directory, can be used to determine the where the binary is and where the source is.
    target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} DEBUG_BINARY_ROOT_DIR="${DEBUG_BINARY_ROOT_DIR}")

    if (CMAKE_CROSSCOMPILING)
        target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} IS_CROSSCOMPILING=1)
    else ()
        target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} IS_CROSSCOMPILING=0)
    endif ()

    if (DEFINED CMAKE_CROSSCOMPILING_EMULATOR)
        target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} IS_EMULATED=1)
    else ()
        target_compile_definitions(${TARGET_NAME} ${INCLUDE_SCOPE} IS_EMULATED=0)
    endif ()
endmacro()

function(_resolve_target OUT_TARGET)
    set(PARSED_PROJECT "")
    set(PARSED_GROUPS "")
    set(PARSED_PACKAGE "")
    set(PARSED_EXTERNAL "")

    # The last keyword seen, which still needs its name
    set(EXPECTING "")

    # How far along the path we are, so order can be enforced
    set(STAGE 0)

    foreach (ARG IN LISTS ARGN)

        # We are expecting a name after one of the keywords
        if (NOT "${EXPECTING}" STREQUAL "")

            # If we find one of the keywords, throw an error
            if ("${ARG}" MATCHES "^(EXTERNAL|PROJECT|GROUP|PACKAGE)$")
                project_message(FATAL_ERROR "${EXPECTING} needs a name, but was followed by the keyword ${ARG}!")
            endif ()

            if ("${EXPECTING}" STREQUAL "EXTERNAL")
                # Should be a real target, it is used as is
                set(PARSED_EXTERNAL ${ARG})
            elseif ("${EXPECTING}" STREQUAL "PROJECT")
                # Found the project
                set(PARSED_PROJECT ${ARG})
            elseif ("${EXPECTING}" STREQUAL "GROUP")
                # Append to the list of groups
                list(APPEND PARSED_GROUPS ${ARG})
            else ()
                # Found the package
                set(PARSED_PACKAGE ${ARG})
            endif ()
            set(EXPECTING "")

            continue()
        endif ()

        # An external target is a single name, so nothing can follow it
        if (NOT "${PARSED_EXTERNAL}" STREQUAL "")
            project_message(FATAL_ERROR "EXTERNAL takes a single target name, but ${PARSED_EXTERNAL} was followed by '${ARG}'!")
        endif ()

        # Check for keywords
        if ("${ARG}" STREQUAL "EXTERNAL")

            # EXTERNAL must be by itself
            if (STAGE GREATER 0)
                project_message(FATAL_ERROR "EXTERNAL must be the first part of the path, and only given once!")
            endif ()

            # No other project semantics follow an external target
            set(STAGE 3)
            set(EXPECTING EXTERNAL)
        elseif ("${ARG}" STREQUAL "PROJECT")

            # PROJECT must be the first input
            if (STAGE GREATER 0)
                project_message(FATAL_ERROR "PROJECT must be the first part of the path, and only given once!")
            endif ()

            set(STAGE 1)
            set(EXPECTING PROJECT)
        elseif ("${ARG}" STREQUAL "GROUP")

            # Group cannot come after the package
            if (STAGE GREATER 2)
                project_message(FATAL_ERROR "GROUP cannot come after PACKAGE!")
            endif ()

            set(STAGE 2)
            set(EXPECTING GROUP)
        elseif ("${ARG}" STREQUAL "PACKAGE")

            # Package must only be declared once
            if (STAGE GREATER 2)
                project_message(FATAL_ERROR "PACKAGE must be the last part of the path, and only given once!")
            endif ()

            set(STAGE 3)
            set(EXPECTING PACKAGE)
        elseif ("${ARG}" MATCHES "^(PRIVATE|PUBLIC|INTERFACE)$")
            project_message(FATAL_ERROR "${ARG} is not part of a path, the link type comes from the function: use public_links or private_links!")
        else ()
            project_message(FATAL_ERROR "Unexpected argument '${ARG}', expected PROJECT, GROUP, PACKAGE or EXTERNAL!")
        endif ()
    endforeach ()

    # Can't end on a keyword
    if (NOT "${EXPECTING}" STREQUAL "")
        project_message(FATAL_ERROR "${EXPECTING} needs a name!")
    endif ()

    # An external target is used as is
    if (NOT "${PARSED_EXTERNAL}" STREQUAL "")
        set(${OUT_TARGET} ${PARSED_EXTERNAL} PARENT_SCOPE)
        return()
    endif ()

    # Must have a link target, it can be a PROJECT, GROUP, or a PACKAGE
    if (STAGE LESS 1)
        project_message(FATAL_ERROR "A link needs at least a PROJECT, GROUP, or a PACKAGE!")
    endif ()

    if ("${PARSED_PROJECT}" STREQUAL "")
        project_message(FATAL_ERROR "Resolve target needs a PROJECT!")
    endif ()

    # Set the resolved target to the project ('cppns')
    set(RESOLVED ${PARSED_PROJECT})

    # Add the group to the resolved target ('cppns' -> 'cppns-util' -> 'cppns-util-core')
    foreach (GROUP IN LISTS PARSED_GROUPS)
        set(RESOLVED ${RESOLVED}-${GROUP})
    endforeach ()

    # Add the package to the resolved target ('cppns-util-core' -> 'cppns-util-core-archive')
    if (NOT "${PARSED_PACKAGE}" STREQUAL "")
        set(RESOLVED ${RESOLVED}-${PARSED_PACKAGE})
    endif ()

    set(${OUT_TARGET} ${RESOLVED} PARENT_SCOPE)
endfunction()

function(_resolve_targets OUT_TARGETS)
    set(PARSED_ARGS "")
    set(FOUND_TARGETS "")

    # Loop through all values, if a new project/external target is stated, use the previous values
    foreach (ARG IN LISTS ARGN)
        if (NOT "${PARSED_ARGS}" STREQUAL "" AND "${ARG}" MATCHES "^(PROJECT|EXTERNAL)$")
            _resolve_target(OUT_TARGET ${PARSED_ARGS})
            list(APPEND FOUND_TARGETS ${OUT_TARGET})
            set(PARSED_ARGS "")
        endif ()
        list(APPEND PARSED_ARGS ${ARG})
    endforeach ()

    # Send the left over arguments
    if (NOT "${PARSED_ARGS}" STREQUAL "")
        _resolve_target(OUT_TARGET ${PARSED_ARGS})
        list(APPEND FOUND_TARGETS ${OUT_TARGET})
    endif ()

    if ("${FOUND_TARGETS}" STREQUAL "")
        project_message(FATAL_ERROR "A link needs at least one target!")
    endif ()

    set(${OUT_TARGETS} ${FOUND_TARGETS} PARENT_SCOPE)
endfunction()

function(_add_exec TARGET_NAME)
    # MinGW doesn't export symbols from executables even with ENABLE_EXPORTS set to ON, it is unsupported
    is_bootstrapper_enabled(IS_BOOTSTRAPPER_ENABLED)
    if (IS_BOOTSTRAPPER_ENABLED)
        project_message(STATUS "Bootstrapper is ENABLED" ${TARGET_NAME})

        _is_bootstrapper_supported(BOOTSTRAPPER_SUPPORTED)
        if (NOT BOOTSTRAPPER_SUPPORTED)
            project_message(WARNING "Bootstrapper is not supported with this platform and compiler, check _is_bootstrapper_supported for more information.")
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

            # Allows run() to be exported from an executable
            set_property(TARGET ${TARGET_NAME} PROPERTY
                    ENABLE_EXPORTS ON
            )

            # Tell the project we are using the bootstrapper, especially useful when testing
            target_compile_definitions(${TARGET_NAME} PRIVATE USING_BOOTSTRAPPER)
        endif ()
    else ()
        project_message(STATUS "Bootstrapper is DISABLED" ${TARGET_NAME})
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
        project_message(STATUS "Executable ${TARGET_NAME} is using an emulator (${CMAKE_CROSSCOMPILING_EMULATOR})!")
    endif ()
endfunction()
