include(${CMAKE_CURRENT_LIST_DIR}/assert.cmake)

function (_link_package_impl LINK_TARGET LINK_VISIBILITY)
    _ensure_package_scope("Cannot link a package outside of package scope!")

    # Cannot link with itself
    if ("${LINK_TARGET}" STREQUAL "${CURRENT_SCOPE_PACKAGE}")
        project_message(FATAL_ERROR "Package ${CURRENT_SCOPE_PACKAGE} cannot link with itself!")
    endif ()

    # A package is inside its ancestors, so linking one would be a cycle.
    # Walk the real parents rather than matching names, 'cppns-test' is not inside 'cppns' even though it starts with it
    set(ANCESTOR ${CURRENT_SCOPE_GROUP})
    while (ANCESTOR)
        if ("${ANCESTOR}" STREQUAL "${LINK_TARGET}")
            project_message(FATAL_ERROR "Package ${CURRENT_SCOPE_PACKAGE} cannot link with its ancestor ${LINK_TARGET}!")
        endif ()
        get_target_property(ANCESTOR ${ANCESTOR} PARENT_GROUP)
    endwhile ()

    # The link type this package supports for the requested one, always INTERFACE for interfaces
    get_target_property(INCLUDE_SCOPE ${CURRENT_SCOPE_PACKAGE} "${LINK_VISIBILITY}_INCLUDE_SCOPE")
    if (NOT INCLUDE_SCOPE)
        package_message(FATAL_ERROR "Cannot link ${LINK_TARGET} as ${LINK_VISIBILITY}, ${CURRENT_SCOPE_PACKAGE} doesn't support that link type!")
    endif ()

    package_message(STATUS "Linked To: ${INCLUDE_SCOPE} ${LINK_TARGET} (asked for ${LINK_VISIBILITY})")
    target_link_libraries(${CURRENT_SCOPE_PACKAGE} ${INCLUDE_SCOPE} ${LINK_TARGET})

    # Append the link for the verification check
    set_property(TARGET ${CURRENT_SCOPE_PACKAGE} APPEND PROPERTY LINKS ${LINK_TARGET})
endfunction()

function (_link_test_impl LINK_TARGET LINK_VISIBILITY)
    _ensure_test_scope("Cannot link a test outside of test scope!")

    set(TEST_TARGET ${CURRENT_SCOPE_PACKAGE}-${CURRENT_SCOPE_TEST})

    # The link type this package supports for the requested one, always INTERFACE for interfaces
    get_target_property(INCLUDE_SCOPE ${TEST_TARGET} "${LINK_VISIBILITY}_INCLUDE_SCOPE")
    if (NOT INCLUDE_SCOPE)
        package_message(FATAL_ERROR "Cannot link ${LINK_TARGET} as ${LINK_VISIBILITY}, ${TEST_TARGET} doesn't support that link type!")
    endif ()

    package_message(STATUS "Linked To: ${INCLUDE_SCOPE} ${LINK_TARGET} (asked for ${LINK_VISIBILITY})")
    target_link_libraries(${TEST_TARGET} ${INCLUDE_SCOPE} ${LINK_TARGET})

    # Append the link for the verification check
    set_property(TARGET ${TEST_TARGET} APPEND PROPERTY LINKS ${LINK_TARGET})

    # Add the test directory of the linked package as an include directory, groups have no directory of their own.
    # A target that is added later (another project or an external target) can't be looked at yet, so it is skipped
    if (TARGET ${LINK_TARGET})
        get_target_property(LINK_PACKAGE_DIR ${LINK_TARGET} PACKAGE_DIR)
        if (LINK_PACKAGE_DIR AND EXISTS "${LINK_PACKAGE_DIR}/test")
            target_include_directories(${TEST_TARGET} ${INCLUDE_SCOPE} "${LINK_PACKAGE_DIR}/test")
        endif ()
    endif ()
endfunction()

# Links the current package to a package or group
function(_link_to_impl LINK_VISIBILITY)

    # Must be an Interface, Public, or Private Link
    if (NOT "${LINK_VISIBILITY}" MATCHES "^(INTERFACE|PUBLIC|PRIVATE)$")
        project_message(FATAL_ERROR "Invalid Link Type ${LINK_VISIBILITY}")
    endif ()

    get_current_scope(SCOPE)

    # Must be a test or package
    if (NOT "${SCOPE}" MATCHES "^(TEST|PACKAGE)$")
        project_message(FATAL_ERROR "Attempted to link while not in the scope of a package or test!")
    endif ()

    _resolve_targets(LINK_TARGETS ${ARGN})

    foreach (LINK_TARGET IN LISTS LINK_TARGETS)
        if ("${SCOPE}" STREQUAL "TEST")
            _link_test_impl(${LINK_TARGET} ${LINK_VISIBILITY})
        else()
            _link_package_impl(${LINK_TARGET} ${LINK_VISIBILITY})
        endif ()
    endforeach ()

endfunction()

function(public_links)
    _link_to_impl(PUBLIC ${ARGN})
endfunction()

function(private_links)
    _link_to_impl(PRIVATE ${ARGN})
endfunction()

# Makes sure everything linked through public_links and private_links is a real target.
# A link can name something that doesn't exist yet (a project or external target that is added later), so define_project
# defers this until the whole configure is done. It runs outside any project scope, so it only uses plain messages.
function(verify_links PROJECT_NAME)

    message(STATUS "${PROJECT_NAME}: Verifying Links are proper...")

    # Both packages and tests record their links
    get_target_property(PROJECT_PACKAGES ${PROJECT_NAME}-settings PACKAGES)
    get_target_property(PROJECT_TESTS ${PROJECT_NAME}-settings TESTS)

    set(MISSING_LINKS 0)
    foreach (SOURCE IN LISTS PROJECT_PACKAGES PROJECT_TESTS)
        get_target_property(SOURCE_LINKS ${SOURCE} LINKS)
        foreach (LINK IN LISTS SOURCE_LINKS)
            if (NOT TARGET ${LINK})
                # Keep going so every missing link is reported by a single configure
                message(SEND_ERROR "${PROJECT_NAME}: ${SOURCE} tried to link to non-existent target ${LINK}")
                math(EXPR MISSING_LINKS "${MISSING_LINKS} + 1")
            endif ()
        endforeach ()
    endforeach ()

    if (MISSING_LINKS EQUAL 0)
        message(STATUS "${PROJECT_NAME}: All Links Checked!")
    endif ()

endfunction()