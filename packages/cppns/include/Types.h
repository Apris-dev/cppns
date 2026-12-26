#pragma once

#include "PlatformDefinition.h"

#ifdef __cplusplus
    #include <cstddef>
    #include <cstdint>

    using uint8 = std::uint8_t; // NOLINT(*-identifier-naming)
    using int8 = std::int8_t; // NOLINT(*-identifier-naming)

    using uint16 = std::uint16_t; // NOLINT(*-identifier-naming)
    using int16 = std::int16_t; // NOLINT(*-identifier-naming)

    using uint32 = std::uint32_t; // NOLINT(*-identifier-naming)
    using int32 = std::int32_t; // NOLINT(*-identifier-naming)

    // Note: 64 bit types on 32 bit machines are likely the same as the 32 bit types
    using uint64 = std::uint64_t; // NOLINT(*-identifier-naming)
    using int64 = std::int64_t; // NOLINT(*-identifier-naming)

    using smallest = uint8; // NOLINT(*-identifier-naming)
    #if USING_WINDOWS || USING_APPLE
        using largest = size_t; // NOLINT(*-identifier-naming)
    #else
        using largest = std::size_t; // NOLINT(*-identifier-naming)
    #endif

    #ifdef __cpp_char8_t
        using char8 = char8_t; // NOLINT(*-identifier-naming)
    #endif
    using char16 = char16_t; // NOLINT(*-identifier-naming)
    using char32 = char32_t; // NOLINT(*-identifier-naming)
#else
    #include <stddef.h>
    #include <stdint.h>
    #include <uchar.h>

    typedef uint8_t uint8; // NOLINT(*-identifier-naming)
    typedef int8_t int8; // NOLINT(*-identifier-naming)

    typedef uint16_t uint16; // NOLINT(*-identifier-naming)
    typedef int16_t int16; // NOLINT(*-identifier-naming)

    typedef uint32_t uint32; // NOLINT(*-identifier-naming)
    typedef int32_t int32; // NOLINT(*-identifier-naming)

    // Note: 64 bit types on 32 bit machines are likely the same as the 32 bit types
    typedef uint64_t uint64; // NOLINT(*-identifier-naming)
    typedef int64_t int64; // NOLINT(*-identifier-naming)

    typedef uint8 smallest; // NOLINT(*-identifier-naming)
    typedef size_t largest; // NOLINT(*-identifier-naming)

    #ifdef __cpp_char8_t
        typedef char8_t char8; // NOLINT(*-identifier-naming)
    #endif
    typedef char16_t char16; // NOLINT(*-identifier-naming)
    typedef char32_t char32; // NOLINT(*-identifier-naming)
#endif