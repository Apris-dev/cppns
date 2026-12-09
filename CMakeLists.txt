# CMake Parent File Requirements
cmake_minimum_required(VERSION 3.29...4.2)

project(
        cppns
        DESCRIPTION "A set of libraries designed to make usage of C++ as simple as possible"
        VERSION 1.0.0
        LANGUAGES CXX C
)

if (${PROJECT_IS_TOP_LEVEL})
    # Set default CXX_STANDARD if top level project
    if (NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 23)
    endif ()
endif ()

include(scripts/packages.cmake)

# Project Definition
define_project(
        cppns # Name
)

add_subdirectory(packages)

add_library(cppns INTERFACE
        packages/util/text/test/StringTest.cpp)

get_target_property(CPPNS_PACKAGES cppns-settings PACKAGES)

foreach (PACKAGE IN LISTS CPPNS_PACKAGES)
    target_link_libraries(cppns INTERFACE ${PACKAGE})
endforeach ()