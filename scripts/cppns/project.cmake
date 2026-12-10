include(${CMAKE_CURRENT_LIST_DIR}/message.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/group.cmake)

function(define_project
        PROJECT_NAME
)
    # Set the project of the current scope
    set(CURRENT_SCOPE_PROJECT ${PROJECT_NAME})
    set(CURRENT_SCOPE_PROJECT ${PROJECT_NAME} PARENT_SCOPE)

    # If CXX Standard is not defined, fallback to c++20
    if(NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 20)
        project_message(WARNING "No CXX standard defined; Using default.")
    endif()

    project_message(STATUS "Using CXX version ${CMAKE_CXX_STANDARD}")

    string(TOUPPER ${PROJECT_NAME} PROJECT_NAME_UPPER)

    # If cross compiling but not emulating, you cannot test
    if (CMAKE_CROSSCOMPILING AND NOT CMAKE_CROSSCOMPILING_EMULATOR)
        option(${PROJECT_NAME_UPPER}_TEST "Enable testing ${PROJECT_NAME} features" OFF)
    else ()
        option(${PROJECT_NAME_UPPER}_TEST "Enable testing ${PROJECT_NAME} features" ${PROJECT_IS_TOP_LEVEL})
    endif ()

    if(${PROJECT_NAME_UPPER}_TEST)
        project_message(STATUS "Enabled Testing")
        set(CMAKE_TESTING_ENABLED ON PARENT_SCOPE)
    endif()

    # Create a library using this project
    # This library has no code and links all other packages in the project to it
    add_library(${PROJECT_NAME}-settings INTERFACE)

    # Set CXX Version
    set_target_properties(${PROJECT_NAME}-settings PROPERTIES
            CXX_STANDARD ${CMAKE_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON
            PACKAGES ""
            TESTING ${${PROJECT_NAME_UPPER}_TEST}
    )

    # Create empty library to link with children
    add_library(${PROJECT_NAME} INTERFACE)

    # Set defaults for targets
    _set_target_defaults(${PROJECT_NAME})

    # Set the scope for this group
    set(CURRENT_SCOPE_GROUP ${PROJECT_NAME} PARENT_SCOPE)

    project_message(STATUS "Using compiler ${CMAKE_CXX_COMPILER_ID} on ${CMAKE_SYSTEM}!")

    project_message(STATUS "Compiling for ${CMAKE_SYSTEM_PROCESSOR} on host ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    project_message(STATUS "Is Cross-Compiling: ${CMAKE_CROSSCOMPILING}")

    add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
    add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

    if(USE_FORWARDING_INCLUDES)
        project_message(STATUS "Forwarding Includes are ENABLED on project ${TARGET_NAME}")
    endif()
endfunction()