function(get_current_scope OUT_SCOPE)
    if (DEFINED CURRENT_SCOPE_TEST)
        set(${OUT_SCOPE} "TEST" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_PACKAGE)
        set(${OUT_SCOPE} "PACKAGE" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_GROUP)
        set(${OUT_SCOPE} "GROUP" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_PROJECT)
        set(${OUT_SCOPE} "PROJECT" PARENT_SCOPE)
    else ()
        set(${OUT_SCOPE} "" PARENT_SCOPE)
    endif ()
endfunction()

function(_ensure_project_scope MESSAGE)
    # Ensure we are in project scope, this can't use project_message since that needs a project to print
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

function(package_message MESSAGE)
    if (ARGC GREATER 1)
        set(TYPE ${MESSAGE})
        set(MESSAGE ${ARGV1})
    else ()
        set(TYPE STATUS)
    endif ()

    get_current_scope(SCOPE)
    if ("${SCOPE}" STREQUAL "TEST")
        message(${TYPE} "${CURRENT_SCOPE_PROJECT} - ${CURRENT_SCOPE_PACKAGE} - ${CURRENT_SCOPE_TEST}: ${MESSAGE}")
    elseif ("${SCOPE}" STREQUAL "PACKAGE")
        message(${TYPE} "${CURRENT_SCOPE_PROJECT} - ${CURRENT_SCOPE_PACKAGE}: ${MESSAGE}")
    else ()
        project_message(FATAL_ERROR "package_message called outside of package or test scope!")
    endif ()
endfunction()

function(_ensure_not_package_scope MESSAGE)
    # Ensure we are not in package scope
    if (DEFINED CURRENT_SCOPE_PACKAGE)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_group_scope MESSAGE)
    # Ensure we are in group scope
    if (NOT DEFINED CURRENT_SCOPE_GROUP)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_not_group_scope MESSAGE)
    # Ensure we are not in group scope
    if (DEFINED CURRENT_SCOPE_GROUP)
        project_message(FATAL_ERROR ${MESSAGE})
    endif ()
endfunction()

function(_ensure_test_scope MESSAGE)
    # Ensure we are in test scope
    if (NOT DEFINED CURRENT_SCOPE_TEST)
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