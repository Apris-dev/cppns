function(get_current_scope OUT_SCOPE)
    if (DEFINED CURRENT_SCOPE_TEST)
        set(${OUT_SCOPE} "TEST" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_PACKAGE)
        set(${OUT_SCOPE} "PACKAGE" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_GROUP AND NOT (DEFINED CURRENT_SCOPE_PROJECT AND "${CURRENT_SCOPE_PROJECT}" STREQUAL "${CURRENT_SCOPE_GROUP}"))
        set(${OUT_SCOPE} "GROUP" PARENT_SCOPE)
    elseif (DEFINED CURRENT_SCOPE_PROJECT)
        set(${OUT_SCOPE} "PROJECT" PARENT_SCOPE)
    else ()
        set(${OUT_SCOPE} "" PARENT_SCOPE)
    endif ()
endfunction()

macro(_set_scope SCOPE TARGET)
    # Set scope for current function
    set(CURRENT_SCOPE_${SCOPE} ${TARGET})

    # Set scope for parent
    set(CURRENT_SCOPE_${SCOPE} ${TARGET} PARENT_SCOPE)
endmacro()

macro(set_project_scope TARGET)
    _set_scope(PROJECT ${TARGET})
endmacro()

macro(set_group_scope TARGET)
    _set_scope(GROUP ${TARGET})
endmacro()

macro(set_package_scope TARGET)
    _set_scope(PACKAGE ${TARGET})
endmacro()

macro(set_test_scope TARGET)
    _set_scope(TEST ${TARGET})
endmacro()

# Only clears scope from the current directory, will be restored after the directory finishes
macro(clear_scope)
    unset(CURRENT_SCOPE_TEST)
    unset(CURRENT_SCOPE_PACKAGE)
    unset(CURRENT_SCOPE_GROUP)
    unset(CURRENT_SCOPE_PROJECT)
endmacro()