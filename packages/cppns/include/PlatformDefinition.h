#pragma once

/*
 * The Class that helps define platform specific things
 * For example: path separators, line endings, and the size of 'long'
 */

// TODO: support more than Linux, Windows, and Mac.  Would need help from outside to support mobile platforms and etc.

#ifdef _WIN32
    #define USING_WINDOWS 1
#else
    #define USING_WINDOWS 0
#endif

#ifdef __linux__
    #define USING_LINUX 1
#else
    #define USING_LINUX 0
#endif

#ifdef __APPLE__
    #define USING_APPLE 1
#else
    #define USING_APPLE 0
#endif

#ifdef __clang__
    #define USING_CLANG 1
#else
    #define USING_CLANG 0
#endif

#if ((defined(__GNUC__) || defined(__GNUG__)) && !USING_CLANG)
    #define USING_GCC 1
#else
    #define USING_GCC 0
#endif

#if USING_WINDOWS
    #ifdef _MSC_VER
        #define USING_MSVC 1
    #else
        #define USING_MSVC 0
    #endif

    #if defined(__MINGW32__) || defined(__MINGW64__)
        #define USING_MINGW 1
    #else
        #define USING_MINGW 0
    #endif
#else
    #define USING_MSVC 0
    #define USING_MINGW 0
#endif

#if defined(__x86_64__) || defined(__amd64__) || defined(_M_X64)
    #define USING_X64 1
    #define USING_64_BIT 1
#elif defined(__i386__) || defined(_M_IX86)
    #define USING_X86 1
    #define USING_32_BIT 1
#elif defined(__aarch64__) || defined(_M_ARM64) || defined(_M_ARM64EC)
    #define USING_ARM64 1
    #define USING_64_BIT 1
#elif defined(__arm__) || defined(_M_ARM)
    #define USING_ARM 1
    #define USING_32_BIT 1
#else
    #error "Unsupported CPU architecture"
#endif

#ifndef USING_WINDOWS
    #define USING_WINDOWS 0
#endif

#ifndef USING_LINUX
    #define USING_LINUX 0
#endif

#ifndef USING_APPLE
    #define USING_APPLE 0
#endif

#if !USING_WINDOWS && !USING_LINUX && !USING_APPLE
    #error "Unsupported platform"
#endif

#ifndef USING_CLANG
    #define USING_CLANG 0
#endif

#ifndef USING_GCC
    #define USING_GCC 0
#endif

#ifndef USING_MSVC
    #define USING_MSVC 0
#endif

#ifndef USING_MINGW
    #define USING_MINGW 0
#endif

#ifndef USING_64_BIT
    #define USING_64_BIT 0
#endif

#ifndef USING_32_BIT
    #define USING_32_BIT 0
#endif

#ifndef USING_X64
    #define USING_X64 0
#endif

#ifndef USING_X86
    #define USING_X86 0
#endif

#ifndef USING_ARM64
    #define USING_ARM64 0
#endif

#ifndef USING_ARM
    #define USING_ARM 0
#endif

#if USING_WINDOWS
    #define PATH_SEPARATOR '\\'
    #define PATH_LIST_SEPARATOR ';'
    #define LINE_ENDING "\r\n"
    #define USING_LF 0
    #define USING_CRLF 1
#elif USING_LINUX
    #define PATH_SEPARATOR '/'
    #define PATH_LIST_SEPARATOR ':'
    #define LINE_ENDING "\n"
    #define USING_LF 1
    #define USING_CRLF 0
#elif USING_APPLE
    #define PATH_SEPARATOR '/'
    #define PATH_LIST_SEPARATOR ':'
    #define LINE_ENDING "\n"
    #define USING_LF 1
    #define USING_CRLF 0
#endif

// Default to CPU LEVEL 1 if not specified
#ifndef CPPNS_CPU_LEVEL
    #define CPPNS_CPU_LEVEL 1
#endif

/*
 * x86 and x64
 */

// SSE2 is always enabled on x64, and is optionally enabled on x86
#if USING_X64 || defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    #define HAS_SSE2 1
#else
    #define HAS_SSE2 0
#endif

// Each of these includes the newer ones, so cl.exe's /arch:AVX512 is also AVX2, AVX and the SSE versions below
#if defined(__AVX__) || defined(__AVX2__) || defined(__AVX512F__)
    #define HAS_AVX 1
#else
    #define HAS_AVX 0
#endif

#if defined(__AVX2__) || defined(__AVX512F__)
    #define HAS_AVX2 1
#else
    #define HAS_AVX2 0
#endif

//SSE3 to SSE4.2 are only seen with AVX on MSVC
#if defined(__SSE3__) || HAS_AVX
    #define HAS_SSE3 1
#else
    #define HAS_SSE3 0
#endif

//SSE3 to SSE4.2 are only seen with AVX on MSVC
#if defined(__SSSE3__) || HAS_AVX
    #define HAS_SSSE3 1
#else
    #define HAS_SSSE3 0
#endif

//SSE3 to SSE4.2 are only seen with AVX on MSVC
#if defined(__SSE4_1__) || HAS_AVX
    #define HAS_SSE4_1 1
#else
    #define HAS_SSE4_1 0
#endif

//SSE3 to SSE4.2 are only seen with AVX on MSVC
#if defined(__SSE4_2__) || HAS_AVX
    #define HAS_SSE4_2 1
#else
    #define HAS_SSE4_2 0
#endif

// A separate flag on GCC and Clang, so it isn't implied by SSE4.2. Any CPU that has AVX has it, which cl.exe relies on
#if defined(__POPCNT__) || (USING_MSVC && !USING_CLANG && HAS_AVX)
    #define HAS_POPCNT 1
#else
    #define HAS_POPCNT 0
#endif

// FMA is enabled on MSVC if AVX2 is
#if defined(__FMA__) || (USING_MSVC && !USING_CLANG && HAS_AVX2)
    #define HAS_FMA 1
#else
    #define HAS_FMA 0
#endif

// BMI, LZCNT and F16C don't have macros on MSVC
#ifdef __F16C__
    #define HAS_F16C 1
#else
    #define HAS_F16C 0
#endif

// BMI, LZCNT and F16C don't have macros on MSVC
#ifdef __BMI__
    #define HAS_BMI 1
#else
    #define HAS_BMI 0
#endif

// BMI, LZCNT and F16C don't have macros on MSVC
#ifdef __BMI2__
    #define HAS_BMI2 1
#else
    #define HAS_BMI2 0
#endif

// BMI, LZCNT and F16C don't have macros on MSVC
#ifdef __LZCNT__
    #define HAS_LZCNT 1
#else
    #define HAS_LZCNT 0
#endif

#ifdef __AVX512F__
    #define HAS_AVX512F 1
#else
    #define HAS_AVX512F 0
#endif

#ifdef __AVX512BW__
    #define HAS_AVX512BW 1
#else
    #define HAS_AVX512BW 0
#endif

#ifdef __AVX512CD__
    #define HAS_AVX512CD 1
#else
    #define HAS_AVX512CD 0
#endif

#ifdef __AVX512DQ__
    #define HAS_AVX512DQ 1
#else
    #define HAS_AVX512DQ 0
#endif

#ifdef __AVX512VL__
    #define HAS_AVX512VL 1
#else
    #define HAS_AVX512VL 0
#endif

// All five of the above, the AVX-512 every CPU with it has (the x86-64-v4 set, CPU level 4)
#if HAS_AVX512F && HAS_AVX512BW && HAS_AVX512CD && HAS_AVX512DQ && HAS_AVX512VL
    #define HAS_AVX512 1
#else
    #define HAS_AVX512 0
#endif

// ARM and ARM64. NEON is always on for ARM64, and cl.exe defines nothing for the extensions after it
#if defined(__ARM_NEON) || defined(__ARM_NEON__) || defined(_M_ARM64)
    #define HAS_NEON 1
#else
    #define HAS_NEON 0
#endif

#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
    #define HAS_NEON_FP16 1
#else
    #define HAS_NEON_FP16 0
#endif

#ifdef __ARM_FEATURE_DOTPROD
    #define HAS_DOTPROD 1
#else
    #define HAS_DOTPROD 0
#endif

#ifdef __ARM_FEATURE_SVE
    #define HAS_SVE 1
#else
    #define HAS_SVE 0
#endif

#ifdef __ARM_FEATURE_SVE2
    #define HAS_SVE2 1
#else
    #define HAS_SVE2 0
#endif