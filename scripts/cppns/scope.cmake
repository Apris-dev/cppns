include_guard(GLOBAL)

# The scope is stored in directory properties instead of variables, so it follows the directory being configured.
foreach (SCOPE IN ITEMS PROJECT GROUP PACKAGE TEST)
    define_property(DIRECTORY PROPERTY CURRENT_SCOPE_${SCOPE} INHERITED
            BRIEF_DOCS "The ${SCOPE} being configured"
            FULL_DOCS "The target of the ${SCOPE} the current directory is in, empty if it isn't in one"
    )
endforeach ()

# Unlike the scopes this is not inherited, so it is only set on the directory that set a package itself
define_property(DIRECTORY PROPERTY CPPNS_PACKAGE_SET_HERE
        BRIEF_DOCS "Whether this directory set its own package scope"
        FULL_DOCS "Set on a directory by set_package_scope, never inherited, so a package scope without it came from a directory above"
)

# Sets OUT_TARGET to the target of the scope, empty if the current directory isn't in one
function(_get_scope SCOPE OUT_TARGET)
    get_directory_property(SCOPE_TARGET CURRENT_SCOPE_${SCOPE})
    set(${OUT_TARGET} "${SCOPE_TARGET}" PARENT_SCOPE)
endfunction()

# An empty value is how a scope is cleared, removing the property would let the directory above show through again
function(_set_scope SCOPE TARGET)
    set_property(DIRECTORY PROPERTY CURRENT_SCOPE_${SCOPE} "${TARGET}")
endfunction()

# Sets OUT_IN_SCOPE to whether the current directory is in the scope
function(_is_in_scope SCOPE OUT_IN_SCOPE)
    _get_scope(${SCOPE} SCOPE_TARGET)
    if ("${SCOPE_TARGET}" STREQUAL "")
        set(${OUT_IN_SCOPE} FALSE PARENT_SCOPE)
    else ()
        set(${OUT_IN_SCOPE} TRUE PARENT_SCOPE)
    endif ()
endfunction()

function(get_project_scope OUT_TARGET)
    _get_scope(PROJECT SCOPE_TARGET)
    set(${OUT_TARGET} "${SCOPE_TARGET}" PARENT_SCOPE)
endfunction()

function(get_group_scope OUT_TARGET)
    _get_scope(GROUP SCOPE_TARGET)
    set(${OUT_TARGET} "${SCOPE_TARGET}" PARENT_SCOPE)
endfunction()

function(get_package_scope OUT_TARGET)
    _get_scope(PACKAGE SCOPE_TARGET)
    set(${OUT_TARGET} "${SCOPE_TARGET}" PARENT_SCOPE)
endfunction()

function(get_test_scope OUT_TARGET)
    _get_scope(TEST SCOPE_TARGET)
    set(${OUT_TARGET} "${SCOPE_TARGET}" PARENT_SCOPE)
endfunction()

# Sets OUT_IN_ANCESTOR_PACKAGE to whether the package scope was set by a directory above the current one
function(_is_in_ancestor_package OUT_IN_ANCESTOR_PACKAGE)
    _is_in_scope(PACKAGE IN_PACKAGE)
    get_directory_property(SET_HERE CPPNS_PACKAGE_SET_HERE)

    if (IN_PACKAGE AND NOT SET_HERE)
        set(${OUT_IN_ANCESTOR_PACKAGE} TRUE PARENT_SCOPE)
    else ()
        set(${OUT_IN_ANCESTOR_PACKAGE} FALSE PARENT_SCOPE)
    endif ()
endfunction()

# Sets OUT_SCOPE to the innermost scope the current directory is in: TEST, PACKAGE, GROUP or PROJECT, empty if none.
# The project is also the root group, so being in that group is the same as being in the project.
function(get_current_scope OUT_SCOPE)
    _is_in_scope(TEST IN_TEST)
    _is_in_scope(PACKAGE IN_PACKAGE)
    _is_in_scope(GROUP IN_GROUP)
    _is_in_scope(PROJECT IN_PROJECT)
    get_project_scope(CURRENT_PROJECT)
    get_group_scope(CURRENT_GROUP)

    if (IN_TEST)
        set(${OUT_SCOPE} "TEST" PARENT_SCOPE)
    elseif (IN_PACKAGE)
        set(${OUT_SCOPE} "PACKAGE" PARENT_SCOPE)
    elseif (IN_GROUP AND NOT "${CURRENT_GROUP}" STREQUAL "${CURRENT_PROJECT}")
        set(${OUT_SCOPE} "GROUP" PARENT_SCOPE)
    elseif (IN_PROJECT)
        set(${OUT_SCOPE} "PROJECT" PARENT_SCOPE)
    else ()
        set(${OUT_SCOPE} "" PARENT_SCOPE)
    endif ()
endfunction()

# These set the scope for the current directory, and every directory added from it after this
function(set_project_scope TARGET)
    _set_scope(PROJECT "${TARGET}")
endfunction()

function(set_group_scope TARGET)
    _set_scope(GROUP "${TARGET}")
endfunction()

function(set_package_scope TARGET)
    _set_scope(PACKAGE "${TARGET}")
    set_property(DIRECTORY PROPERTY CPPNS_PACKAGE_SET_HERE TRUE)
endfunction()

function(set_test_scope TARGET)
    _set_scope(TEST "${TARGET}")
endfunction()

# Ends the package set earlier in this directory, so the next one starts outside of any package. A package inherited from
# a directory above is left alone, creating a package inside it is an error. Nothing else ends a package, a block() has no
# effect on it, so the last package of a directory stays set for the rest of that directory.
function(end_package_scope)
    _is_in_ancestor_package(IS_IN_ANCESTOR)
    if (NOT IS_IN_ANCESTOR)
        _set_scope(PACKAGE "")
    endif ()
endfunction()

# Hides the scope inherited from the directories above, so a project defined in a directory that is already inside
# another project starts with nothing. The directory above keeps its scope.
function(clear_scope)
    foreach (SCOPE IN ITEMS TEST PACKAGE GROUP PROJECT)
        _set_scope(${SCOPE} "")
    endforeach ()
endfunction()
