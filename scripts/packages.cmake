include(${CMAKE_CURRENT_LIST_DIR}/cppns/assert.cmake)

# The bootstrapper gives package executables the ability to dynamically load all dlls before launching
if (NOT CMAKE_CXX_COMPILER_ID MATCHES "MSVC" AND CMAKE_SYSTEM_NAME MATCHES "Windows")
    message(WARNING "Bootstrapper is disabled on ${CMAKE_CXX_COMPILER_ID} on Windows by default when testing.")
    option(USE_BOOTSTRAPPER "" OFF)
else ()
    option(USE_BOOTSTRAPPER "" ON)
endif ()

option(USE_FORWARDING_INCLUDES "Enforces a specific format for includes, ie: '{Project}/{Package}/{File}'" ON)
option(CPPNS_VERIFY_HEADERS "Compile every package header on its own, which also gives IDEs a compile command for each one" OFF)

include(${CMAKE_CURRENT_LIST_DIR}/cppns/cpu.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cppns/project.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cppns/group.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cppns/packages.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cppns/link.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cppns/testing.cmake)
