include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Quickly adds a test for packages
function(add_package_test TEST_NAME)
    _ensure_package_scope("Tried to add test ${TEST_NAME} while not inside package scope.")

    project_message(STATUS "Configuring Test: ${TEST_NAME}")

    # Set the test of the current scope
    set_test_scope(${TEST_NAME})

    get_project_scope(PROJECT)
    get_package_scope(CURRENT_PACKAGE)

    set(TEST_TARGET ${CURRENT_PACKAGE}-${TEST_NAME})

    # Add test as executable and link to package
    _add_exec(${TEST_TARGET} ${ARGN})
    target_link_libraries(${TEST_TARGET} PRIVATE ${CURRENT_PACKAGE})

    # On an interface link, nothing links to an executable, so an INTERFACE link would only drop the dependency from the executable itself
    set_target_properties(${TEST_TARGET} PROPERTIES
            PUBLIC_INCLUDE_SCOPE "PUBLIC"
            PRIVATE_INCLUDE_SCOPE "PRIVATE"
    )

    _set_target_defaults(${TEST_TARGET} PUBLIC)

    # Add CTest
    add_test(NAME ${TEST_TARGET} COMMAND ${TEST_TARGET})

    # Append to the list of tests
    set_property(TARGET ${PROJECT}-settings APPEND PROPERTY TESTS ${TEST_TARGET})
endfunction()