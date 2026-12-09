include(${CMAKE_CURRENT_LIST_DIR}/util.cmake)

# Removes forwarding headers an earlier configure wrote that this one didn't, like ones from renamed sources or removed packages.
function(prune_forwarding_includes)
    if (NOT USE_FORWARDING_INCLUDES)
        return()
    endif ()

    set(FORWARDING_MANIFEST "${CMAKE_BINARY_DIR}/forwarding-includes.txt")
    get_property(WRITTEN_HEADERS GLOBAL PROPERTY CPPNS_FORWARDING_INCLUDES_WRITTEN)

    if (EXISTS "${FORWARDING_MANIFEST}")
        file(STRINGS "${FORWARDING_MANIFEST}" PREVIOUS_HEADERS)
        foreach (PREVIOUS_HEADER IN LISTS PREVIOUS_HEADERS)
            # Only ever delete from this build directory, in case the manifest was copied here from somewhere else
            cmake_path(IS_PREFIX CMAKE_BINARY_DIR "${PREVIOUS_HEADER}" NORMALIZE IN_BUILD_DIR)
            if (IN_BUILD_DIR AND NOT PREVIOUS_HEADER IN_LIST WRITTEN_HEADERS)
                file(REMOVE "${PREVIOUS_HEADER}")
            endif ()
        endforeach ()
    endif ()

    list(JOIN WRITTEN_HEADERS "\n" MANIFEST_CONTENT)
    file(WRITE "${FORWARDING_MANIFEST}" "${MANIFEST_CONTENT}")
endfunction()

# Adds all packages and parses tests, should only be called once
function(add_packages)
    _ensure_project_scope("Must call 'add_packages' from within project scope!")
    _ensure_not_package_scope("Cannot call 'add_packages' from within package scope!")

    set(PACKAGE_SCOPE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

    foreach (PACKAGE IN LISTS ARGN)
        add_subdirectory(${PACKAGE})
    endforeach ()

    get_target_property(PROJECT_PACKAGES ${CURRENT_SCOPE_PROJECT}-settings PACKAGES)
    get_target_property(IS_TESTING ${CURRENT_SCOPE_PROJECT}-settings TESTING)

    # Enable testing for each package if requested
    # We do this after creating the packages so the tests dont need to be ordered
    if (${IS_TESTING})
        add_subdirectory(testing)
        foreach(PACKAGE IN LISTS PROJECT_PACKAGES)
            get_target_property(TARGET_PACKAGE_DIR ${PACKAGE} PACKAGE_DIR)

            if (EXISTS "${TARGET_PACKAGE_DIR}/test")
                block()
                    set(CURRENT_SCOPE_PACKAGE ${PACKAGE})
                    add_subdirectory(${TARGET_PACKAGE_DIR}/test)
                endblock()
            endif ()
        endforeach ()
    endif ()

    # Everything is added now, so any forwarding header that wasn't written this time is stale
    prune_forwarding_includes()
endfunction()