#pragma once

#include "PlatformDefinition.h"

#define _CPPNS_CONCAT(x, y) x##y // NOLINT
#define CONCAT(x, y) _CPPNS_CONCAT(x, y)

#if USING_MSVC
    #define EXPORT __declspec(dllexport)
#else
    #define EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
#define EXPORTC extern "C" EXPORT
#else
#define EXPORTC EXPORT
#endif

#ifdef USING_BOOTSTRAPPER
    #define cppns_main EXPORTC int run
#else
    #define cppns_main int main
#endif

// MSVC might not set __cplusplus properly
#ifdef __cplusplus
    #if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
        #define CXX_VERSION _MSVC_LANG
    #else
        #define CXX_VERSION __cplusplus
    #endif

    #define USING_CXX20 (CXX_VERSION > 201703L)
    #define USING_CXX23 (CXX_VERSION > 202002L)
    #define USING_CXX26 (CXX_VERSION > 202302L)

    #if USING_CXX20
        #define constexpr_20 constexpr
    #else
        #define constexpr_20 inline
    #endif

    #if USING_CXX23
        #define constexpr_23 constexpr
    #else
        #define constexpr_23 inline
    #endif

#else
    #define CXX_VERSION 0
    #define USING_CXX20 0
    #define USING_CXX23 0
    #define USING_CXX26 0
#endif