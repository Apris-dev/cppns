include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Creates a group inside the current group (the project is the root group)
function(add_group GROUP_NAME)
    _ensure_project_scope("Group ${GROUP_NAME} must be created in project scope!")
    _ensure_not_package_scope("Group ${GROUP_NAME} was created in the scope of a package!")
    # CURRENT_SCOPE_GROUP should always be set if inside a project
    _ensure_group_scope("Group ${GROUP_NAME} did not have CURRENT_SCOPE_GROUP set, is it inside a project?")

    set(GROUP_TARGET ${CURRENT_SCOPE_GROUP}-${GROUP_NAME})

    _ensure_is_not_target(${GROUP_TARGET} "Group ${GROUP_NAME} already exists!")

    project_message(STATUS "Configuring Group: ${GROUP_NAME}")

    # Create empty library to link with children
    add_library(${GROUP_TARGET} INTERFACE)

    # Remember the parent, so a package can tell which groups it is inside of without matching names
    set_target_properties(${GROUP_TARGET} PROPERTIES PARENT_GROUP ${CURRENT_SCOPE_GROUP})

    # Link parent group with child group (current group)
    target_link_libraries(${CURRENT_SCOPE_GROUP} INTERFACE ${GROUP_TARGET})

    # Add this group to the list of groups
    set_property(TARGET ${CURRENT_SCOPE_PROJECT}-settings APPEND PROPERTY GROUPS ${GROUP_TARGET})

    # Set the scope for this group
    set_group_scope(${GROUP_TARGET})

    # Add each supplied subdirectory (packages or subgroups)
    foreach (CHILD IN LISTS ARGN)
        add_subdirectory(${CHILD})
    endforeach ()
endfunction()
