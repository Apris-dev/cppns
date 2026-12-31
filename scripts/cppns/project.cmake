include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/assert.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/layout.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/link.cmake)

# Removes forwarding headers an earlier configure wrote that this one didn't, like ones from renamed sources or removed packages.
function(prune_forwarding_includes)
    are_forwarding_includes_enabled(ARE_FORWARDING_INCLUDES_ENABLED)
    if (NOT ARE_FORWARDING_INCLUDES_ENABLED)
        return()
    endif ()

    set(FORWARDING_MANIFEST "${CMAKE_BINARY_DIR}/forwarding-includes.txt")
    get_property(WRITTEN_HEADERS GLOBAL PROPERTY CPPNS_FORWARDING_INCLUDES_WRITTEN)

    if (EXISTS "${FORWARDING_MANIFEST}")
        file(STRINGS "${FORWARDING_MANIFEST}" PREVIOUS_HEADERS)
        foreach (PREVIOUS_HEADER IN LISTS PREVIOUS_HEADERS)
            # Only ever delete from this build directory, in case the manifest was copied here from somewhere else
            cmake_path(IS_PREFIX CMAKE_BINARY_DIR "${PREVIOUS_HEADER}" NORMALIZE IN_BUILD_DIR)
            if (IN_BUILD_DIR AND NOT PREVIOUS_HEADER IN_LIST WRITTEN_HEADERS)
                file(REMOVE "${PREVIOUS_HEADER}")
            endif ()
        endforeach ()
    endif ()

    list(JOIN WRITTEN_HEADERS "\n" MANIFEST_CONTENT)
    file(WRITE "${FORWARDING_MANIFEST}" "${MANIFEST_CONTENT}")
endfunction()

# Adds the test directory of a package, if it has one.
function(_add_package_test_directory PACKAGE)
    get_target_property(PACKAGE_SOURCE_DIR ${PACKAGE} PACKAGE_DIR)
    if (NOT EXISTS "${PACKAGE_SOURCE_DIR}/test")
        return()
    endif ()

    get_package_scope(PREVIOUS_PACKAGE)
    set_package_scope(${PACKAGE})
    add_subdirectory(${PACKAGE_SOURCE_DIR}/test)
    set_package_scope("${PREVIOUS_PACKAGE}")
endfunction()

# define_project(<name> <package subdirectory> [CPU_LEVEL <1-4>] [FORWARDING_INCLUDES <ON|OFF>] [BOOTSTRAPPER <ON|OFF>]
#         [LAYOUT <PORTABLE|USER|SERVICE>] [RESOURCES_DIR <name>] [CONFIG_DIR <name>] [DATA_DIR <name>] [CACHE_DIR <name>])
macro(define_project
        PROJECT_NAME
        PACKAGE_SUBDIRECTORY
)
    clear_scope()

    # Set the project of the current scope
    set_project_scope(${PROJECT_NAME})

    cmake_parse_arguments(_DEFINE_PROJECT "" "CPU_LEVEL;FORWARDING_INCLUDES;BOOTSTRAPPER;LAYOUT;RESOURCES_DIR;CONFIG_DIR;DATA_DIR;CACHE_DIR" "" ${ARGN})
    if (_DEFINE_PROJECT_UNPARSED_ARGUMENTS)
        project_message(FATAL_ERROR "Unexpected arguments to define_project: ${_DEFINE_PROJECT_UNPARSED_ARGUMENTS}")
    endif ()
    if (_DEFINE_PROJECT_KEYWORDS_MISSING_VALUES)
        project_message(FATAL_ERROR "define_project: ${_DEFINE_PROJECT_KEYWORDS_MISSING_VALUES} needs a value")
    endif ()

    # The whole build has to share one level, so only the top level project picks it, and CPPNS_CPU_LEVEL overrides that
    if (DEFINED _DEFINE_PROJECT_CPU_LEVEL)
        if (NOT PROJECT_IS_TOP_LEVEL)
            project_message(STATUS "Ignoring CPU_LEVEL ${_DEFINE_PROJECT_CPU_LEVEL}, only the top level project chooses the CPU level")
        elseif (NOT CPPNS_CPU_LEVEL STREQUAL "")
            project_message(STATUS "CPPNS_CPU_LEVEL=${CPPNS_CPU_LEVEL} overrides CPU_LEVEL ${_DEFINE_PROJECT_CPU_LEVEL}")
        else ()
            _cppns_apply_cpu_level("${_DEFINE_PROJECT_CPU_LEVEL}" "define_project(${PROJECT_NAME} CPU_LEVEL)")
        endif ()
    endif ()

    if (DEFINED _DEFINE_PROJECT_FORWARDING_INCLUDES)
        if (_DEFINE_PROJECT_FORWARDING_INCLUDES)
            project_message(STATUS "Forwarding includes are ENABLED!")
        else ()
            project_message(STATUS "Forwarding includes are DISABLED!")
        endif ()
    else ()
        project_message(STATUS "No Forwarding include preference specified, default ENABLED!")
        set(_DEFINE_PROJECT_FORWARDING_INCLUDES ON)
    endif ()

    if (DEFINED _DEFINE_PROJECT_BOOTSTRAPPER)
        if (_DEFINE_PROJECT_BOOTSTRAPPER)
            project_message(STATUS "Boostrapper is ENABLED!")
        else ()
            project_message(STATUS "Bootstrapper is DISABLED!")
        endif ()
    else ()
        project_message(STATUS "No Bootstrapper preference specified, default DISABLED!")
        set(_DEFINE_PROJECT_BOOTSTRAPPER OFF)
    endif ()

    # If CXX Standard is not defined, fallback to c++20
    if(NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 20)
        project_message(WARNING "No CXX standard defined; Using default.")
    endif()

    project_message(STATUS "Using CXX version ${CMAKE_CXX_STANDARD}")

    string(REPLACE "-" "_" MACRO_NAME ${PROJECT_NAME})
    string(TOUPPER ${MACRO_NAME} MACRO_NAME)

    # If cross compiling but not emulating, you cannot test
    if (CMAKE_CROSSCOMPILING AND NOT CMAKE_CROSSCOMPILING_EMULATOR AND NOT CPPNS_HOST_CAN_RUN_TARGET)
        option(${MACRO_NAME}_TEST "Enable testing ${PROJECT_NAME} features" OFF)
    else ()
        option(${MACRO_NAME}_TEST "Enable testing ${PROJECT_NAME} features" ${PROJECT_IS_TOP_LEVEL})
    endif ()

    if(${MACRO_NAME}_TEST)
        project_message(STATUS "Enabled Testing")
        enable_testing()
    endif()

    # Create a library using this project
    # This library has no code and links all other packages in the project to it
    add_library(${PROJECT_NAME}-settings INTERFACE)

    # Set CXX Version
    set_target_properties(${PROJECT_NAME}-settings PROPERTIES
            CXX_STANDARD ${CMAKE_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON
            PACKAGES ""
            TESTS ""
            TESTING ${${MACRO_NAME}_TEST}
            FORWARDING_INCLUDES ${_DEFINE_PROJECT_FORWARDING_INCLUDES}
    )

    _define_project_layout(${PROJECT_NAME}
            "${_DEFINE_PROJECT_LAYOUT}"
            "${_DEFINE_PROJECT_RESOURCES_DIR}"
            "${_DEFINE_PROJECT_CONFIG_DIR}"
            "${_DEFINE_PROJECT_DATA_DIR}"
            "${_DEFINE_PROJECT_CACHE_DIR}"
    )

    # Create empty library to link with children
    add_library(${PROJECT_NAME} INTERFACE)

    # Track every project
    set_property(GLOBAL APPEND PROPERTY CPPNS_PROJECTS ${PROJECT_NAME})

    # Set the scope for this group
    set_group_scope(${PROJECT_NAME})

    project_message(STATUS "Using compiler ${CMAKE_CXX_COMPILER_ID} on ${CMAKE_SYSTEM}!")

    project_message(STATUS "Compiling for ${CMAKE_SYSTEM_PROCESSOR} on host ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    project_message(STATUS "Is Cross-Compiling: ${CMAKE_CROSSCOMPILING}")

    # Project Options

    option(${MACRO_NAME}_USE_BOOTSTRAPPER "Gives package executables the ability to dynamically load all dlls before launching" ${_DEFINE_PROJECT_BOOTSTRAPPER})
    option(${MACRO_NAME}_VERIFY_HEADERS "Compile every package header on its own, which also gives IDEs a compile command for each one" OFF)

    # Compile Options

    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
    add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

    # 32-bit ARM GCC prints a "parameter passing ... changed in GCC N.M" note for every use of a type the ABI changed
    # for (e.g. std::format_args through std::vformat). Everything is built with the same compiler, so it is just noise.
    add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,GNU>:-Wno-psabi>")

    if(_DEFINE_PROJECT_FORWARDING_INCLUDES)
        project_message(STATUS "Forwarding Includes are ENABLED on project ${PROJECT_NAME}")
    endif()

    set(PACKAGE_SCOPE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${PACKAGE_SUBDIRECTORY}")

    # Add each supplied package subdirectory
    add_subdirectory(${PACKAGE_SUBDIRECTORY})

    get_target_property(PROJECT_PACKAGES ${PROJECT_NAME}-settings PACKAGES)

    # Enable testing for each package if requested
    # We do this after creating the packages so the tests dont need to be ordered
    if (${MACRO_NAME}_TEST)
        foreach(PACKAGE IN LISTS PROJECT_PACKAGES)
            _add_package_test_directory(${PACKAGE})
        endforeach ()
    endif ()

    # A link can name a target from a project or external library that is added after this one, so check them once the
    # whole configure is done instead of here
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL verify_links ${PROJECT_NAME})

    # Everything is added now, so any forwarding header that wasn't written this time is stale
    prune_forwarding_includes()
endmacro()

function(are_forwarding_includes_enabled OUT_IS_ENABLED)
    get_project_scope(PROJECT)
    get_target_property(ENABLED ${PROJECT}-settings FORWARDING_INCLUDES)
    set(${OUT_IS_ENABLED} ${ENABLED} PARENT_SCOPE)
endfunction()

macro(_get_project_option OPTION_NAME OUT_IS_ENABLED)
    get_project_scope(PROJECT_NAME)
    string(REPLACE "-" "_" MACRO_NAME ${PROJECT_NAME})
    string(TOUPPER ${MACRO_NAME} MACRO_NAME)
    set(${OUT_IS_ENABLED} "${${MACRO_NAME}_${OPTION_NAME}}" PARENT_SCOPE)
endmacro()

function(is_bootstrapper_enabled OUT_IS_ENABLED)
    _get_project_option(USE_BOOTSTRAPPER ${OUT_IS_ENABLED})
endfunction()

function(is_verifying_headers_enabled OUT_IS_ENABLED)
    _get_project_option(VERIFY_HEADERS ${OUT_IS_ENABLED})
endfunction()