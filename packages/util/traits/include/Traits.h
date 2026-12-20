#pragma once

#include <type_traits>
#include <concepts>

namespace Is {
    // Character types are integral, but whether plain char is signed differs between platforms (unsigned on ARM Linux)
    template <typename TType>
    concept Character = std::is_same_v<std::remove_cv_t<TType>, char>
        || std::is_same_v<std::remove_cv_t<TType>, wchar_t>
#ifdef __cpp_char8_t
        || std::is_same_v<std::remove_cv_t<TType>, char8_t>
#endif
        || std::is_same_v<std::remove_cv_t<TType>, char16_t>
        || std::is_same_v<std::remove_cv_t<TType>, char32_t>;

    // Any built-in number type, excluding bool and character types. int8/uint8 (signed/unsigned char) are allowed.
    template <typename TType>
    concept Arithmetic = std::is_arithmetic_v<TType> && !std::is_same_v<std::remove_cv_t<TType>, bool> && !Character<TType>;

    template <typename TType>
    concept FloatingPoint = std::is_floating_point_v<TType>;
}