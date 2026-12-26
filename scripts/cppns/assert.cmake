include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/scope.cmake)

function(project_message TYPE MESSAGE)
    _ensure_project_scope("Cannot print project message outside of project scope")

    get_current_scope(SCOPE)
    if ("${SCOPE}" STREQUAL "TEST")
        message(${TYPE} "      ${MESSAGE}")
    elseif ("${SCOPE}" STREQUAL "PACKAGE")
        message(${TYPE} "    ${MESSAGE}")
    elseif ("${SCOPE}" STREQUAL "GROUP")
        message(${TYPE} "  ${MESSAGE}")
    else ()
        get_project_scope(PROJECT)
        message(${TYPE} "${PROJECT}: ${MESSAGE}")
    endif ()
endfunction()

function(_ensure_project_scope MESSAGE)
    # Ensure we are in project scope
    _is_in_scope(PROJECT IN_PROJECT)
    if (NOT IN_PROJECT)
        message(FATAL_ERROR "${MESSAGE}")
    endif ()
endfunction()

function(_ensure_package_scope MESSAGE)
    # Ensure we are in package scope
    _is_in_scope(PACKAGE IN_PACKAGE)
    if (NOT IN_PACKAGE)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_not_package_scope MESSAGE)
    # Ensure we are not in the scope of another package, one set earlier in this directory is not in the way
    _is_in_ancestor_package(IS_IN)
    if (IS_IN)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_group_scope MESSAGE)
    # Ensure we are in group scope
    _is_in_scope(GROUP IN_GROUP)
    if (NOT IN_GROUP)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_not_group_scope MESSAGE)
    # Ensure we are not in group scope
    _is_in_scope(GROUP IN_GROUP)
    if (IN_GROUP)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_test_scope MESSAGE)
    # Ensure we are in test scope
    _is_in_scope(TEST IN_TEST)
    if (NOT IN_TEST)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_target TARGET_NAME MESSAGE)
    if (NOT TARGET ${TARGET_NAME})
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_not_target TARGET_NAME MESSAGE)
    if (TARGET ${TARGET_NAME})
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_project PROJECT_NAME MESSAGE)
    # Get all projects
    get_property(PROJECTS GLOBAL PROPERTY CPPNS_PROJECTS)

    # Ensure target project is in the list
    if (NOT ${PROJECT_NAME} IN_LIST PROJECTS)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_package_is_in_project PROJECT_NAME LIBRARY_NAME MESSAGE)
    _ensure_is_project(${PROJECT_NAME} ${MESSAGE})

    # Get Packages
    get_target_property(PROJECT_PACKAGES ${PROJECT_NAME}-settings PACKAGES)

    # Ensure target package is part of the same project
    if (NOT ${LIBRARY_NAME} IN_LIST PROJECT_PACKAGES)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_group_is_in_project PROJECT_NAME GROUP_NAME MESSAGE)
    _ensure_is_project(${PROJECT_NAME} ${MESSAGE})

    # Get Packages
    get_target_property(PROJECT_GROUPS ${PROJECT_NAME}-settings GROUPS)

    # Ensure target package is part of the same project
    if (NOT ${GROUP_NAME} IN_LIST PROJECT_GROUPS)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_is_package LIBRARY_NAME MESSAGE)
    _ensure_is_target(${LIBRARY_NAME} ${MESSAGE})

    # Get all projects
    get_property(PROJECTS GLOBAL PROPERTY CPPNS_PROJECTS)

    foreach (PROJECT IN LISTS PROJECTS)
        # Get Packages
        get_target_property(PROJECT_PACKAGES ${PROJECT}-settings PACKAGES)

        # If the package is in a project, we can safely return
        if (${LIBRARY_NAME} IN_LIST PROJECT_PACKAGES)
            return()
        endif ()
    endforeach ()

    project_message(FATAL_ERROR ${MESSAGE})
endfunction()

function(_ensure_is_not_package LIBRARY_NAME MESSAGE)
    # Get all projects
    get_property(PROJECTS GLOBAL PROPERTY CPPNS_PROJECTS)

    # Ensure target package is part of the same project
    foreach (PROJECT IN LISTS PROJECTS)
        # Get Packages
        get_target_property(PROJECT_PACKAGES ${PROJECT}-settings PACKAGES)

        # If the package is in a project, throw an error
        if (${LIBRARY_NAME} IN_LIST PROJECT_PACKAGES)
            project_message(FATAL_ERROR ${MESSAGE})
        endif ()
    endforeach ()
endfunction()
