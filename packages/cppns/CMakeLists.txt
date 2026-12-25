add_project_precompiled_package(
        include/Paths.h
        include/Env.h
)

# windows.h otherwise defines min/max macros, which break any function named min or max (e.g. Math::min, std::min).
# Defined on the target rather than in a header so it applies regardless of include order.
target_compile_definitions(cppns-pch INTERFACE $<$<PLATFORM_ID:Windows>:NOMINMAX>)

target_precompile_headers(cppns-pch INTERFACE
        include/Common.h
        include/PlatformDefinition.h
        include/Types.h
)