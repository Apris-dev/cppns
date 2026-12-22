#pragma once

#include <cstddef>
#include <cstdint>

#include "PlatformDefinition.h"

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
