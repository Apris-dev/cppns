include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Quickly adds a test for packages
function(add_package_test TEST_NAME)
    _ensure_package_scope("Tried to add test ${TEST_NAME} while not inside package scope.")

    # Add test as executable and link to package
    _add_exec(${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} ${ARGN})
    target_link_libraries(${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} PRIVATE ${CURRENT_SCOPE_PACKAGE})

    # Add CTest
    add_test(NAME ${CURRENT_SCOPE_PACKAGE}-${TEST_NAME} COMMAND ${CURRENT_SCOPE_PACKAGE}-${TEST_NAME})

    # Set the test of the current scope
    set(CURRENT_SCOPE_TEST ${TEST_NAME} PARENT_SCOPE)
endfunction()

# Quickly link a test to another package
function(link_package_test LIBRARY_NAME)
    _ensure_test_scope("Tried to link test to library ${LIBRARY_NAME} while not inside test scope.")
    _ensure_is_package(${LIBRARY_NAME} "Cannot link test ${CURRENT_SCOPE_TEST} to ${LIBRARY_NAME}, Package ${LIBRARY_NAME} does not exist!")

    target_link_libraries(${CURRENT_SCOPE_PACKAGE}-${CURRENT_SCOPE_TEST} PRIVATE ${LIBRARY_NAME})

    get_target_property(LIBRARY_PACKAGE_DIR ${LIBRARY_NAME} PACKAGE_DIR)

    # Add test directory of the target package as an include directory
    if (EXISTS "${LIBRARY_PACKAGE_DIR}/test")
        target_include_directories(${CURRENT_SCOPE_PACKAGE}-${CURRENT_SCOPE_TEST} PRIVATE "${CMAKE_SOURCE_DIR}/packages/${LIBRARY_NAME}/test")
    endif()

endfunction()