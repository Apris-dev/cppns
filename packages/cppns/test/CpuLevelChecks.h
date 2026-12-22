#pragma once

/*
 * Checks that the CPU level this is compiled for (see CPU Levels in README.md) turns on the instruction sets
 * scripts/cppns/cpu.cmake gives it flags for. CMake passes the level in as CPPNS_CPU_LEVEL and the HAS_* macros say
 * what the compiler was really told to use, so a level whose flags a compiler ignores or gets wrong fails here.
 *
 * Everything is a static_assert, so a wrong level fails the build of the file that includes this and says which
 * instruction set is missing. It also means a level can be checked on a CPU that can't run it, like level 4 without
 * AVX-512, by only compiling it.
 *
 * Each level includes the ones below it. Where a compiler can't say whether an instruction set is on, the check is
 * skipped: cl.exe has no macro for most of them (see PlatformDefinition.h), and macOS on ARM64 gets no flags from any
 * level because it already targets Apple M1 or newer.
 *
 * PlatformDefinition.h has to come first. The precompiled header does that for CpuLevelTest.cpp, and
 * CpuLevelChecks.cpp includes it.
 */

#ifndef CPPNS_CPU_LEVEL
    #error "Include PlatformDefinition.h before CpuLevelChecks.h"
#endif

#define CPU_LEVEL_STRING_IMPL(x) #x
#define CPU_LEVEL_STRING(x) CPU_LEVEL_STRING_IMPL(x)

#define EXPECT_ENABLED(macro)                                                                                          \
    static_assert(macro, "CPU level " CPU_LEVEL_STRING(CPPNS_CPU_LEVEL) " should enable " #macro ", see cpu.cmake")

#define EXPECT_IMPLIES(macro, implied) static_assert(!(macro) || (implied), #macro " should also turn on " #implied)

// cl.exe, not clang-cl, which defines the same macros as Clang
#define CPU_LEVEL_TEST_CL_EXE (USING_MSVC && !USING_CLANG)

static_assert(CPPNS_CPU_LEVEL >= 1 && CPPNS_CPU_LEVEL <= 4, "CPPNS_CPU_LEVEL should be 1, 2, 3 or 4");

// Instruction sets that include others
EXPECT_IMPLIES(HAS_SSE3, HAS_SSE2);
EXPECT_IMPLIES(HAS_SSSE3, HAS_SSE3);
EXPECT_IMPLIES(HAS_SSE4_1, HAS_SSSE3);
EXPECT_IMPLIES(HAS_SSE4_2, HAS_SSE4_1);
EXPECT_IMPLIES(HAS_AVX, HAS_SSE4_2);
EXPECT_IMPLIES(HAS_AVX2, HAS_AVX);
EXPECT_IMPLIES(HAS_AVX512, HAS_AVX2);

// x86 and ARM instruction sets never show up on the other
static_assert(!((USING_X64 || USING_X86) && HAS_NEON), "NEON should be off on x86");
static_assert(!((USING_ARM64 || USING_ARM) && HAS_SSE2), "SSE2 should be off on ARM");

#if USING_X64 || USING_X86
    // x64 always has SSE2, whatever the level
    #if USING_X64
        EXPECT_ENABLED(HAS_SSE2);
    #endif

    // Level 2 is x86-64-v2. cl.exe has no macro for /arch:SSE4.2, so there is nothing to check for it
    #if CPPNS_CPU_LEVEL >= 2 && !CPU_LEVEL_TEST_CL_EXE
        EXPECT_ENABLED(HAS_SSE2);
        EXPECT_ENABLED(HAS_SSE3);
        EXPECT_ENABLED(HAS_SSSE3);
        EXPECT_ENABLED(HAS_SSE4_1);
        EXPECT_ENABLED(HAS_SSE4_2);
        EXPECT_ENABLED(HAS_POPCNT);
    #endif

    // Level 3 is x86-64-v3. cl.exe defines macros for AVX and AVX2, and /arch:AVX2 enables FMA, but not for the rest
    #if CPPNS_CPU_LEVEL >= 3
        EXPECT_ENABLED(HAS_AVX);
        EXPECT_ENABLED(HAS_AVX2);
        EXPECT_ENABLED(HAS_FMA);
    #endif

    #if CPPNS_CPU_LEVEL >= 3 && !CPU_LEVEL_TEST_CL_EXE
        EXPECT_ENABLED(HAS_F16C);
        EXPECT_ENABLED(HAS_BMI);
        EXPECT_ENABLED(HAS_BMI2);
        EXPECT_ENABLED(HAS_LZCNT);
    #endif

    // Level 4 is x86-64-v4
    #if CPPNS_CPU_LEVEL >= 4
        EXPECT_ENABLED(HAS_AVX512F);
        EXPECT_ENABLED(HAS_AVX512BW);
        EXPECT_ENABLED(HAS_AVX512CD);
        EXPECT_ENABLED(HAS_AVX512DQ);
        EXPECT_ENABLED(HAS_AVX512VL);
        EXPECT_ENABLED(HAS_AVX512);
    #endif
#endif

#if USING_ARM64
    // NEON is part of every ARM64 CPU
    EXPECT_ENABLED(HAS_NEON);

    // Level 3 is armv8.2-a with FP16 and the dot product, level 4 is armv9-a with SVE2. cl.exe defines no macros for
    // them
    #if !CPU_LEVEL_TEST_CL_EXE && !USING_APPLE
        #if CPPNS_CPU_LEVEL >= 3
            EXPECT_ENABLED(HAS_NEON_FP16);
            EXPECT_ENABLED(HAS_DOTPROD);
        #endif

        #if CPPNS_CPU_LEVEL >= 4
            EXPECT_ENABLED(HAS_SVE);
            EXPECT_ENABLED(HAS_SVE2);
        #endif
    #endif
#endif

#if USING_ARM
    // Level 2 is armv7-a with NEON
    #if CPPNS_CPU_LEVEL >= 2 && !CPU_LEVEL_TEST_CL_EXE
        EXPECT_ENABLED(HAS_NEON);
    #endif
#endif
