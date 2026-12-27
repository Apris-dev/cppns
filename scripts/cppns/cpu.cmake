include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/../toolchains/common/arch.cmake)

# CPU levels are numbered 1-4 on every architecture: 1 is the toolchain's default, and each level above it targets newer
# CPUs. What a level enables differs per architecture (see the CPU Levels section of README.md). A level that adds
# nothing new for an architecture or compiler uses the highest level below it that does.
set(CPPNS_CPU_LEVEL "" CACHE STRING "CPU level (1-4) to build for, overriding the top level project's CPU_LEVEL. Empty keeps the project's choice.")
set_property(CACHE CPPNS_CPU_LEVEL PROPERTY STRINGS "" 1 2 3 4)

# Every target links this. The flags need to reach consumers too: an inline function compiled at two levels in two
# translation units can have the linker keep the newer copy, which then crashes on older CPUs.
add_library(cppns-cpu-level INTERFACE)

# Each flag function below takes the level and sets OUT_FLAGS to that level's flags in the caller's scope. Level 1 has
# no flags, so it reads an unset FLAGS_1 and comes out empty.

# GCC, Clang and AppleClang: x86 and x64 use the x86-64-v2, v3 and v4 psABI feature sets, spelled out so they also work for 32 bit targets
function(_cppns_gcc_clang_x86_flags LEVEL OUT_FLAGS)
    set(FLAGS_2 -msse3 -mssse3 -msse4.1 -msse4.2 -mpopcnt -mcx16 -msahf)
    set(FLAGS_3 ${FLAGS_2} -mavx -mavx2 -mbmi -mbmi2 -mf16c -mfma -mlzcnt -mmovbe -mxsave)
    set(FLAGS_4 ${FLAGS_3} -mavx512f -mavx512bw -mavx512cd -mavx512dq -mavx512vl)
    set(${OUT_FLAGS} "${FLAGS_${LEVEL}}" PARENT_SCOPE)
endfunction()

function(_cppns_gcc_clang_aarch64_flags LEVEL OUT_FLAGS)
    set(FLAGS_2 -march=armv8.2-a)
    set(FLAGS_3 -march=armv8.2-a+fp16+dotprod)
    set(FLAGS_4 -march=armv9-a+fp16)
    set(${OUT_FLAGS} "${FLAGS_${LEVEL}}" PARENT_SCOPE)
endfunction()

function(_cppns_gcc_clang_arm_flags LEVEL OUT_FLAGS)
    set(FLAGS_2 -march=armv7-a -mfpu=neon)
    set(FLAGS_3 -march=armv8-a -mfpu=neon-fp-armv8)
    set(FLAGS_4 ${FLAGS_3})
    set(${OUT_FLAGS} "${FLAGS_${LEVEL}}" PARENT_SCOPE)
endfunction()

# GCC doesn't realign the stack for AVX spills on Windows (GCC bug 54412), so have the assembler use unaligned moves
function(_cppns_gcc_windows_avx_flags LEVEL OUT_FLAGS)
    set(FLAGS "")
    if (LEVEL GREATER_EQUAL 3 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND (WIN32 OR CYGWIN))
        set(FLAGS -Wa,-muse-unaligned-vector-move)
    endif ()
    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

function(_cppns_msvc_x86_flags LEVEL OUT_FLAGS)
    set(FLAGS_2 /arch:SSE4.2)
    set(FLAGS_3 /arch:AVX2)
    set(FLAGS_4 /arch:AVX512)
    set(${OUT_FLAGS} "${FLAGS_${LEVEL}}" PARENT_SCOPE)
endfunction()

# Levels 3 and 4 stay at level 2, MSVC ARM64 has no clear equivalent for dotprod or SVE2
function(_cppns_msvc_aarch64_flags LEVEL OUT_FLAGS)
    set(FLAGS_2 /arch:armv8.2)
    set(FLAGS_3 ${FLAGS_2})
    set(FLAGS_4 ${FLAGS_2})
    set(${OUT_FLAGS} "${FLAGS_${LEVEL}}" PARENT_SCOPE)
endfunction()

# Picks the flags for GCC, Clang and AppleClang, which also covers MinGW and the Clang underneath clang-cl
function(_cppns_gcc_clang_flags LEVEL ARCH OUT_FLAGS)
    set(FLAGS "")
    if (ARCH MATCHES "^(x86_64|i386)$")
        _cppns_gcc_clang_x86_flags(${LEVEL} FLAGS)
        _cppns_gcc_windows_avx_flags(${LEVEL} WINDOWS_FLAGS)
        list(APPEND FLAGS ${WINDOWS_FLAGS})
    elseif (ARCH STREQUAL "aarch64" AND NOT APPLE)
        # macOS on ARM64 already targets Apple M1 or newer, which is past level 3, and no Apple CPU has level 4's SVE2
        _cppns_gcc_clang_aarch64_flags(${LEVEL} FLAGS)
    elseif (ARCH STREQUAL "arm")
        _cppns_gcc_clang_arm_flags(${LEVEL} FLAGS)
    endif ()
    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

function(_cppns_msvc_flags LEVEL ARCH OUT_FLAGS)
    set(FLAGS "")
    if (ARCH MATCHES "^(x86_64|i386)$")
        _cppns_msvc_x86_flags(${LEVEL} FLAGS)
    elseif (ARCH STREQUAL "aarch64")
        _cppns_msvc_aarch64_flags(${LEVEL} FLAGS)
    endif ()
    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

# clang-cl takes MSVC style options, so Clang's own options need /clang: in front of them
function(_cppns_forward_flags_to_clang_cl OUT_FLAGS)
    set(FLAGS ${ARGN})
    list(TRANSFORM FLAGS PREPEND "/clang:")
    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

# Picks the flags for whichever compiler is building
function(_cppns_cpu_level_flags LEVEL ARCH OUT_FLAGS)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        _cppns_msvc_flags(${LEVEL} "${ARCH}" FLAGS)
    else ()
        _cppns_gcc_clang_flags(${LEVEL} "${ARCH}" FLAGS)
        if (FLAGS AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            _cppns_forward_flags_to_clang_cl(FLAGS ${FLAGS})
        endif ()
    endif ()
    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

# A universal macOS build has several architectures, which are returned as the unchanged list so no flags match it
function(_cppns_apple_target_arch OUT_ARCH)
    list(LENGTH CMAKE_OSX_ARCHITECTURES ARCH_COUNT)
    if (ARCH_COUNT GREATER 1)
        set(${OUT_ARCH} "${CMAKE_OSX_ARCHITECTURES}" PARENT_SCOPE)
    else ()
        _cppns_normalize_arch("${CMAKE_OSX_ARCHITECTURES}" ARCH)
        set(${OUT_ARCH} "${ARCH}" PARENT_SCOPE)
    endif ()
endfunction()

# The architecture being built for, which is not always what CMAKE_SYSTEM_PROCESSOR says
function(_cppns_target_arch OUT_ARCH)
    if (APPLE AND CMAKE_OSX_ARCHITECTURES)
        _cppns_apple_target_arch(ARCH)
    elseif (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID)
        # Visual Studio generators with -A report the host in CMAKE_SYSTEM_PROCESSOR, the compiler knows what it targets
        _cppns_normalize_arch("${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" ARCH)
    else ()
        _cppns_normalize_arch("${CMAKE_SYSTEM_PROCESSOR}" ARCH)
    endif ()
    set(${OUT_ARCH} "${ARCH}" PARENT_SCOPE)
endfunction()

# Gives a target a CPU level
function(_cppns_add_cpu_level_to_target TARGET SCOPE LEVEL OUT_FLAGS)
    # Code can read the level as CPPNS_CPU_LEVEL (PlatformDefinition.h), which is how the CPU level test knows what the
    # flags below are supposed to turn on. It is set even when the level adds no flags, so the test checks that too.
    target_compile_definitions(${TARGET} ${SCOPE} CPPNS_CPU_LEVEL=${LEVEL})

    # Get the CPU flags for the target architecture and the current compiler
    _cppns_target_arch(ARCH)
    _cppns_cpu_level_flags(${LEVEL} "${ARCH}" FLAGS)

    if (FLAGS)
        # Other languages, like RC for Windows resources, reject these flags, so they only go to C and C++ style sources
        list(JOIN FLAGS "$<SEMICOLON>" FLAGS_GENEX)
        target_compile_options(${TARGET} ${SCOPE} "$<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:${FLAGS_GENEX}>")
    endif ()

    set(${OUT_FLAGS} "${FLAGS}" PARENT_SCOPE)
endfunction()

# Applies a CPU level to every target. SOURCE names where the level came from, for messages.
function(_cppns_apply_cpu_level LEVEL SOURCE)
    if (NOT LEVEL MATCHES "^[1-4]$")
        message(FATAL_ERROR "cppns: ${SOURCE} must be 1, 2, 3 or 4, got '${LEVEL}'")
    endif ()

    # If SOURCE asks for a newer cpu level than already set, throw an error
    # TODO: should only throw if higher? (requirement/limit)
    get_property(APPLIED_LEVEL GLOBAL PROPERTY CPPNS_APPLIED_CPU_LEVEL)
    if (APPLIED_LEVEL AND NOT APPLIED_LEVEL STREQUAL LEVEL)
        message(FATAL_ERROR "cppns: ${SOURCE} asks for CPU level ${LEVEL}, but level ${APPLIED_LEVEL} is already applied")
    endif ()

    # Return if the applied level is already set
    if (APPLIED_LEVEL)
        return()
    endif ()

    set_property(GLOBAL PROPERTY CPPNS_APPLIED_CPU_LEVEL ${LEVEL})

    # Every cppns target links this, so they all get the level
    _cppns_add_cpu_level_to_target(cppns-cpu-level INTERFACE ${LEVEL} FLAGS)
    _cppns_target_arch(ARCH)

    if (FLAGS)
        # Add the flags to a string and print
        list(JOIN FLAGS " " FLAGS_TEXT)
        message(STATUS "cppns: CPU level ${LEVEL} on ${ARCH} from ${SOURCE}: ${FLAGS_TEXT}")
    else ()
        message(STATUS "cppns: CPU level ${LEVEL} from ${SOURCE} adds nothing on ${ARCH} with ${CMAKE_CXX_COMPILER_ID}, using the toolchain default")
    endif ()
endfunction()

if (NOT CPPNS_CPU_LEVEL STREQUAL "")
    _cppns_apply_cpu_level("${CPPNS_CPU_LEVEL}" CPPNS_CPU_LEVEL)
endif ()
