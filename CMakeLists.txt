# CMake Parent File Requirements
cmake_minimum_required(VERSION 3.21)

project(
        cppns
        DESCRIPTION "A set of libraries designed to make usage of C++ as simple as possible"
        VERSION 1.0.0
        LANGUAGES CXX C
)

if (PROJECT_IS_TOP_LEVEL)
    # Set default CXX_STANDARD if top level project
    if (NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 23)
    endif ()
endif ()

include(scripts/packages.cmake)

# The bootstrapper is what the package tests need, so default it on when cppns is built on its own and can support it
_is_bootstrapper_supported(BOOTSTRAPPER_SUPPORTED)
if (PROJECT_IS_TOP_LEVEL AND BOOTSTRAPPER_SUPPORTED)
    set(CPPNS_BOOTSTRAPPER_DEFAULT ON)
else ()
    set(CPPNS_BOOTSTRAPPER_DEFAULT OFF)
endif ()

# Project Definition
define_project(
        cppns # Name
        packages
        CPU_LEVEL 1
        FORWARDING_INCLUDES ON
        BOOTSTRAPPER ${CPPNS_BOOTSTRAPPER_DEFAULT}
)

if (CPPNS_TEST)
    add_subdirectory(scripts/cppns/test)
endif ()