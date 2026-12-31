include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/assert.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Where an application keeps its files, relative to its root (the parent of the directory its executable is in).
# Paths.h turns these into real paths at runtime, and the Directories section of README.md documents them.

# Directory names end up in a generated C++ string and are joined to the root, so they can't escape either
function(_ensure_layout_directory KEYWORD DIRECTORY)
    if (IS_ABSOLUTE "${DIRECTORY}" OR "${DIRECTORY}" MATCHES "[\"\\\\]|(^|/)\\.\\.(/|$)")
        project_message(FATAL_ERROR "define_project: ${KEYWORD} must be a directory inside the project's root, got '${DIRECTORY}'")
    endif ()
endfunction()

# Creates the <PROJECT>_LAYOUT option and sets OUT_LAYOUT to its value
function(_get_layout_option PROJECT DEFAULT_LAYOUT OUT_LAYOUT)
    string(REPLACE "-" "_" MACRO_NAME ${PROJECT})
    string(TOUPPER ${MACRO_NAME} MACRO_NAME)

    set(${MACRO_NAME}_LAYOUT "${DEFAULT_LAYOUT}" CACHE STRING "Where ${PROJECT} keeps its files: PORTABLE (all in one directory), USER (the current user's directories) or SERVICE (the machine's directories)")
    set_property(CACHE ${MACRO_NAME}_LAYOUT PROPERTY STRINGS PORTABLE USER SERVICE)

    if (NOT "${${MACRO_NAME}_LAYOUT}" MATCHES "^(PORTABLE|USER|SERVICE)$")
        project_message(FATAL_ERROR "${MACRO_NAME}_LAYOUT must be PORTABLE, USER or SERVICE, got '${${MACRO_NAME}_LAYOUT}'")
    endif ()

    set(${OUT_LAYOUT} "${${MACRO_NAME}_LAYOUT}" PARENT_SCOPE)
endfunction()

# Gives VARIABLE a value in the scope of the caller if it has none
function(_set_if_empty VARIABLE VALUE)
    if ("${${VARIABLE}}" STREQUAL "")
        set(${VARIABLE} "${VALUE}" PARENT_SCOPE)
    endif ()
endfunction()

# Generates the source that tells a project's binaries which layout they were built with. It is a source instead of
# compile definitions so that exactly one file knows the values. Inline code reading a definition would break the one
# definition rule as soon as two targets with different layouts are linked together. Empty arguments get
# their default.
function(_define_project_layout PROJECT DEFAULT_LAYOUT RESOURCES_DIR CONFIG_DIR DATA_DIR CACHE_DIR)
    _set_if_empty(DEFAULT_LAYOUT PORTABLE)
    _set_if_empty(RESOURCES_DIR resources)
    _set_if_empty(CONFIG_DIR config)
    _set_if_empty(DATA_DIR data)
    _set_if_empty(CACHE_DIR cache)

    _ensure_layout_directory(RESOURCES_DIR "${RESOURCES_DIR}")
    _ensure_layout_directory(CONFIG_DIR "${CONFIG_DIR}")
    _ensure_layout_directory(DATA_DIR "${DATA_DIR}")
    _ensure_layout_directory(CACHE_DIR "${CACHE_DIR}")

    _get_layout_option(${PROJECT} ${DEFAULT_LAYOUT} LAYOUT)

    # The source directory keeps its name in every layout, only where it ends up changes
    set(RESOURCES_SOURCE_DIR "${RESOURCES_DIR}")

    # Installed programs follow the /usr convention. Windows has no such thing, programs there have their resources in
    # their own directory like a PORTABLE one. The rest are the machine's directories on Linux, relative to the root.
    # The other OSes have their own places for those, and every OS does for the user's.
    if (NOT LAYOUT STREQUAL "PORTABLE" AND NOT WIN32)
        set(RESOURCES_DIR "share/${PROJECT}")
        set(CONFIG_DIR "etc/${PROJECT}")
        set(DATA_DIR "var/lib/${PROJECT}")
        set(CACHE_DIR "var/cache/${PROJECT}")
    endif ()

    set(LAYOUT_SOURCE "${CMAKE_BINARY_DIR}/layouts/${PROJECT}.cpp")
    configure_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/BuildLayout.cpp.in "${LAYOUT_SOURCE}" @ONLY)

    set_target_properties(${PROJECT}-settings PROPERTIES
            LAYOUT_SOURCE "${LAYOUT_SOURCE}"
            RESOURCES_SOURCE_DIR "${RESOURCES_SOURCE_DIR}"
            RESOURCES_DIR "${RESOURCES_DIR}"
    )

    project_message(STATUS "Using the ${LAYOUT} directory layout")
endfunction()

# Compiles a layout source into every binary that links TARGET, however indirectly: the one of the project that made the
# binary, or cppns' own for a target that wasn't made by the cppns helpers.
function(_add_layout_source TARGET)
    get_target_property(DEFAULT_SOURCE cppns-settings LAYOUT_SOURCE)
    set(PROJECT_SOURCE "$<TARGET_PROPERTY:CPPNS_LAYOUT_SOURCE>")
    set(LAYOUT_SOURCE "$<IF:$<BOOL:${PROJECT_SOURCE}>,${PROJECT_SOURCE},${DEFAULT_SOURCE}>")

    # Object libraries are merged into a binary that already has its own
    target_sources(${TARGET} INTERFACE "$<$<NOT:$<STREQUAL:$<TARGET_PROPERTY:TYPE>,OBJECT_LIBRARY>>:${LAYOUT_SOURCE}>")
endfunction()

# Builds a target's binary into a bin directory, the same place every layout ships it in, so the root is found the same
# way in the build tree. An output directory chosen by the user is kept.
function(_set_binary_directory TARGET)
    # The generator expression stops multi-config generators from adding their own directory after bin
    set(BINARY_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/bin")

    # Libraries go beside the executables, the bootstrapper loads them from there. A dll counts as RUNTIME
    foreach (KIND IN ITEMS RUNTIME LIBRARY)
        if (NOT CMAKE_${KIND}_OUTPUT_DIRECTORY)
            set_target_properties(${TARGET} PROPERTIES ${KIND}_OUTPUT_DIRECTORY "${BINARY_DIRECTORY}")
        endif ()
    endforeach ()
endfunction()

# Makes the resources directory next to the CMakeLists.txt of an executable, if there is one, show up where the
# executable looks for its resources.
function(_stage_resources TARGET)
    get_project_scope(PROJECT)
    get_target_property(RESOURCES_SOURCE_DIR ${PROJECT}-settings RESOURCES_SOURCE_DIR)
    get_target_property(RESOURCES_DIR ${PROJECT}-settings RESOURCES_DIR)

    set(SOURCE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${RESOURCES_SOURCE_DIR}")
    if (NOT IS_DIRECTORY "${SOURCE_DIRECTORY}")
        return()
    endif ()

    # Executables that are built into the same directory share their resources, so they also share the target that stages
    # them. Two staging the same directory at once would race each other.
    get_target_property(BINARY_DIRECTORY ${TARGET} RUNTIME_OUTPUT_DIRECTORY)
    set(STAGE_KEY "CPPNS_STAGED:${BINARY_DIRECTORY}/${RESOURCES_DIR}")
    get_property(STAGE_TARGET GLOBAL PROPERTY "${STAGE_KEY}")

    if (NOT STAGE_TARGET)
        set(STAGE_TARGET ${TARGET}-resources)
        add_custom_target(${STAGE_TARGET}
                COMMAND ${CMAKE_COMMAND}
                "-DSOURCE=${SOURCE_DIRECTORY}"
                "-DDESTINATION=$<TARGET_FILE_DIR:${TARGET}>/../${RESOURCES_DIR}"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/StageResources.cmake"
                COMMENT "Staging ${SOURCE_DIRECTORY}"
                VERBATIM
        )
        set_target_properties(${STAGE_TARGET} PROPERTIES STAGED_FROM "${SOURCE_DIRECTORY}")
        set_property(GLOBAL PROPERTY "${STAGE_KEY}" ${STAGE_TARGET})
    endif ()

    get_target_property(STAGED_FROM ${STAGE_TARGET} STAGED_FROM)
    if (NOT "${STAGED_FROM}" STREQUAL "${SOURCE_DIRECTORY}")
        project_message(FATAL_ERROR "${TARGET} is built into the same directory as other executables, but ${SOURCE_DIRECTORY} and ${STAGED_FROM} can't both be its resources. Unset CMAKE_RUNTIME_OUTPUT_DIRECTORY or merge them.")
    endif ()

    add_dependencies(${TARGET} ${STAGE_TARGET})
endfunction()
