include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Creates a group inside the current group (the project is the root group)
function(add_group GROUP_NAME)
    _ensure_project_scope("Group ${GROUP_NAME} must be created in project scope!")
    _ensure_not_package_scope("Group ${GROUP_NAME} was created in the scope of a package!")
    # The group scope should always be set if inside a project
    _ensure_group_scope("Group ${GROUP_NAME} did not have a group scope set, is it inside a project?")

    get_project_scope(PROJECT)
    get_group_scope(PARENT_GROUP)

    set(GROUP_TARGET ${PARENT_GROUP}-${GROUP_NAME})

    _ensure_is_not_target(${GROUP_TARGET} "Group ${GROUP_NAME} already exists!")

    project_message(STATUS "Configuring Group: ${GROUP_NAME}")

    # Create empty library to link with children
    add_library(${GROUP_TARGET} INTERFACE)

    # Remember the parent, so a package can tell which groups it is inside of without matching names
    set_target_properties(${GROUP_TARGET} PROPERTIES PARENT_GROUP ${PARENT_GROUP})

    # Link parent group with child group (current group)
    target_link_libraries(${PARENT_GROUP} INTERFACE ${GROUP_TARGET})

    # Add this group to the list of groups
    set_property(TARGET ${PROJECT}-settings APPEND PROPERTY GROUPS ${GROUP_TARGET})

    # Set the scope for this group
    set_group_scope(${GROUP_TARGET})

    # Add each supplied subdirectory (packages or subgroups)
    foreach (CHILD IN LISTS ARGN)
        add_subdirectory(${CHILD})
    endforeach ()
endfunction()
