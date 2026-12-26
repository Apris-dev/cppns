# The test, built at the CPU level the build was configured for
add_package_test(CpuLevelTest
        CpuLevelTest.cpp
)

# A compile-only copy of the checks for each other level, so every build checks all of them and not only the configured
# one. They are plain targets on purpose: anything made by the helpers, or linked to cppns-pch, also gets the configured
# level's flags. Nothing links them and nothing runs, so a level can be checked on a CPU that can't run it.
foreach (LEVEL IN ITEMS 2 3 4)
    set(LEVEL_TARGET cppns-pch-CpuLevelTest-${LEVEL})
    add_library(${LEVEL_TARGET} OBJECT CpuLevelChecks.cpp)
    target_include_directories(${LEVEL_TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
    target_compile_features(${LEVEL_TARGET} PRIVATE cxx_std_20)
    _cppns_add_cpu_level_to_target(${LEVEL_TARGET} PRIVATE ${LEVEL} LEVEL_FLAGS)
endforeach ()

# Test a plain C file with the cppns-pch
add_package_test(CTest
    CTest.c
)

target_compile_definitions(cppns-pch-CTest
    INTERFACE C_EXTENSIONS=0
)