// ReSharper disable CppRedundantCastExpression
#pragma once

#include <concepts>
#include <type_traits>
#include <string>
#include "fast_float.h"
#include "UTF.h"

namespace Convert {
    template<typename TTo> struct Tag {};

    template<typename TTo, typename... TArgs>
    concept is_convertible_v = (sizeof...(TArgs) == 1 && (std::is_same_v<TTo, TArgs> && ...)) ||
    requires(TArgs... inArgs) {
        { convert(inArgs..., Tag<TTo>{}) } -> std::convertible_to<TTo>;
    };

    template<typename TTo, typename TFrom, typename... TFromArgs>
    requires is_convertible_v<TTo, TFrom, TFromArgs...>
    constexpr TTo to(const TFrom& inFrom, TFromArgs... inFromArgs) {
        if constexpr (std::is_same_v<TTo, TFrom> && sizeof...(TFromArgs) <= 0) {
            return inFrom;
        } else {
            return convert(inFrom, std::forward<TFromArgs>(inFromArgs)..., Tag<TTo>{});
        }
    }
}


// Bool Conversions
namespace Convert {
    template <std::same_as<bool> TBool>
    constexpr char convert(const TBool x, Tag<char>) { return x ? 't' : 'f'; }

    template <std::same_as<bool> TBool>
    constexpr unsigned char convert(const TBool x, Tag<unsigned char>) { return x ? 't' : 'f'; }

    template <std::same_as<bool> TBool>
    constexpr signed char convert(const TBool x, Tag<signed char>) { return x ? 't' : 'f'; }

    template <std::same_as<bool> TBool>
    constexpr wchar_t convert(const TBool x, Tag<wchar_t>) { return x ? L't' : L'f'; }

#ifdef __cpp_char8_t
    template <std::same_as<bool> TBool>
    constexpr char8 convert(const TBool x, Tag<char8>) { return x ? u8't' : u8'f'; }
#endif

    template <std::same_as<bool> TBool>
    constexpr char16 convert(const TBool x, Tag<char16>) { return x ? u't' : u'f'; }

    template <std::same_as<bool> TBool>
    constexpr char32 convert(const TBool x, Tag<char32>) { return x ? U't' : U'f'; }

    template <std::same_as<bool> TBool>
    constexpr unsigned short convert(const TBool x, Tag<unsigned short>) { return x ? 1u : 0u; }

    template <std::same_as<bool> TBool>
    constexpr short convert(const TBool x, Tag<short>) { return x ? 1 : 0; }

    template <std::same_as<bool> TBool>
    constexpr unsigned int convert(const TBool x, Tag<unsigned int>) { return x ? 1u : 0u; }

    template <std::same_as<bool> TBool>
    constexpr int convert(const TBool x, Tag<int>) { return x ? 1 : 0; }

    template <std::same_as<bool> TBool>
    constexpr unsigned long convert(const TBool x, Tag<unsigned long>) { return x ? 1ul : 0ul; }

    template <std::same_as<bool> TBool>
    constexpr long convert(const TBool x, Tag<long>) { return x ? 1l : 0l; }

    template <std::same_as<bool> TBool>
    constexpr unsigned long long convert(const TBool x, Tag<unsigned long long>) { return x ? 1ull : 0ull; }

    template <std::same_as<bool> TBool>
    constexpr long long convert(const TBool x, Tag<long long>) { return x ? 1ll : 0ll; }

    template <std::same_as<bool> TBool>
    constexpr float convert(const TBool x, Tag<float>) { return x ? 1.f : 0.f; }

    template <std::same_as<bool> TBool>
    constexpr double convert(const TBool x, Tag<double>) { return x ? 1.0 : 0.0; }

    template <std::same_as<bool> TBool>
    constexpr long double convert(const TBool x, Tag<long double>) { return x ? 1.0 : 0.0; }

    template <std::same_as<bool> TBool>
    constexpr std::string convert(const TBool x, Tag<std::string>) { return x ? "true" : "false"; }

    template <std::same_as<bool> TBool>
    constexpr std::wstring convert(const TBool x, Tag<std::wstring>) { return x ? L"true" : L"false"; }

#ifdef __cpp_char8_t
    template <std::same_as<bool> TBool>
    constexpr std::u8string convert(const TBool x, Tag<std::u8string>) { return x ? u8"true" : u8"false"; }
#endif

    template <std::same_as<bool> TBool>
    constexpr std::u16string convert(const TBool x, Tag<std::u16string>) { return x ? u"true" : u"false"; }

    template <std::same_as<bool> TBool>
    constexpr std::u32string convert(const TBool x, Tag<std::u32string>) { return x ? U"true" : U"false"; }
}

// Char Conversions
namespace Convert {
    template <typename TType, typename... TArgs>
    constexpr bool any_of_v = (std::is_same_v<TType, TArgs> || ...);

    template <typename TType>
    constexpr bool is_char_v = any_of_v<std::remove_cv_t<TType>, char, signed char, unsigned char, wchar_t,
#ifdef __cpp_char8_t
        char8_t,
#endif
        char16_t, char32_t>;

    template <typename TChar>
    requires is_char_v<TChar>
    constexpr bool convert(const TChar& inType, Tag<bool>) {
        return inType == static_cast<TChar>('t');
    }

#define CONVERT_TO_SIMPLE(type) \
    template <typename TChar> \
    requires is_char_v<TChar> \
    constexpr type convert(const TChar& inType, Tag<type>) { \
        return static_cast<type>(inType); \
    }

    CONVERT_TO_SIMPLE(char)
    CONVERT_TO_SIMPLE(unsigned char)
    CONVERT_TO_SIMPLE(signed char)
    CONVERT_TO_SIMPLE(wchar_t)
    CONVERT_TO_SIMPLE(char8)
    CONVERT_TO_SIMPLE(char16)
    CONVERT_TO_SIMPLE(char32)
    CONVERT_TO_SIMPLE(unsigned short)
    CONVERT_TO_SIMPLE(short)
    CONVERT_TO_SIMPLE(unsigned int)
    CONVERT_TO_SIMPLE(int)
    CONVERT_TO_SIMPLE(unsigned long)
    CONVERT_TO_SIMPLE(long)
    CONVERT_TO_SIMPLE(unsigned long long)
    CONVERT_TO_SIMPLE(long long)
    CONVERT_TO_SIMPLE(float)
    CONVERT_TO_SIMPLE(double)
    CONVERT_TO_SIMPLE(long double)

#undef CONVERT_TO_SIMPLE

    template <typename TChar, std::same_as<char> TFrom>
    requires is_char_v<TChar>
    constexpr std::basic_string<TChar> convert(const TFrom& inType, Tag<std::basic_string<TChar>>) {
        return std::basic_string<TChar>{Convert::to<TChar>(inType)};
    }

    template <typename TChar, std::same_as<unsigned char> TFrom>
    requires is_char_v<TChar>
    constexpr std::basic_string<TChar> convert(const TFrom& inType, Tag<std::basic_string<TChar>>) {
        return std::basic_string<TChar>{Convert::to<TChar>(inType)};
    }

    template <typename TChar, std::same_as<signed char> TFrom>
    requires is_char_v<TChar>
    constexpr std::basic_string<TChar> convert(const TFrom& inType, Tag<std::basic_string<TChar>>) {
        return std::basic_string<TChar>{Convert::to<TChar>(inType)};
    }

    template <typename TChar, std::same_as<char8> TFrom>
    requires is_char_v<TChar>
    constexpr std::basic_string<TChar> convert(const TFrom& inType, Tag<std::basic_string<TChar>>) {
        return std::basic_string<TChar>{Convert::to<TChar>(inType)};
    }

    template <std::same_as<wchar_t> TFrom>
    constexpr std::string convert(const TFrom& inType, Tag<std::string>) {
        std::string str;
        str.reserve(sizeof(wchar_t));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<wchar_t> TFrom>
    constexpr std::wstring convert(const TFrom& inType, Tag<std::wstring>) {
        return std::wstring{inType};
    }

    template <std::same_as<wchar_t> TFrom>
    constexpr std::u8string convert(const TFrom& inType, Tag<std::u8string>) {
        std::u8string str;
        str.reserve(sizeof(wchar_t));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<wchar_t> TFrom>
    constexpr std::u16string convert(const TFrom& inType, Tag<std::u16string>) {
#if USING_WINDOWS
        return std::u16string{Convert::to<char16>(inType)};
#else
        std::u16string str;
        str.reserve(sizeof(wchar_t) / sizeof(std::u16string::value_type));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
#endif
    }

    template <std::same_as<wchar_t> TFrom>
    constexpr std::u32string convert(const TFrom& inType, Tag<std::u32string>) {
        return std::u32string{Convert::to<char32>(inType)};
    }

    template <std::same_as<char16> TFrom>
    constexpr std::string convert(const TFrom& inType, Tag<std::string>) {
        std::string str;
        str.reserve(sizeof(char16));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<char16> TFrom>
    constexpr std::wstring convert(const TFrom& inType, Tag<std::wstring>) {
        return std::wstring{Convert::to<wchar_t>(inType)};
    }

    template <std::same_as<char16> TFrom>
    constexpr std::u8string convert(const TFrom& inType, Tag<std::u8string>) {
        std::u8string str;
        str.reserve(sizeof(char16));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<char16> TFrom>
    constexpr std::u16string convert(const TFrom& inType, Tag<std::u16string>) {
        return std::u16string{Convert::to<char16>(inType)};
    }

    template <std::same_as<char16> TFrom>
    constexpr std::u32string convert(const TFrom& inType, Tag<std::u32string>) {
        return std::u32string{Convert::to<char32>(inType)};
    }

    template <std::same_as<char32> TFrom>
    constexpr std::string convert(const TFrom& inType, Tag<std::string>) {
        std::string str;
        str.reserve(sizeof(char32));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<char32> TFrom>
    constexpr std::wstring convert(const TFrom& inType, Tag<std::wstring>) {
#if USING_WINDOWS
        std::wstring str;
        str.reserve(sizeof(char32) / sizeof(std::wstring::value_type));
        const char32 c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
#else
        return std::wstring{Convert::to<wchar_t>(inType)};
#endif
    }

    template <std::same_as<char32> TFrom>
    constexpr std::u8string convert(const TFrom& inType, Tag<std::u8string>) {
        std::u8string str;
        str.reserve(sizeof(char32));
        const auto c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<char32> TFrom>
    constexpr std::u16string convert(const TFrom& inType, Tag<std::u16string>) {
        std::u16string str;
        str.reserve(sizeof(char32) / sizeof(std::u16string::value_type));
        const char32 c = Convert::to<char32>(inType);
        UTF::appendUTF(str, c);
        return str;
    }

    template <std::same_as<char32> TFrom>
    constexpr std::u32string convert(const TFrom& inType, Tag<std::u32string>) {
        return std::u32string{Convert::to<char32>(inType)};
    }
}

// Integer Conversions
namespace Convert {
    template <typename TType>
    constexpr bool is_integer_v = std::is_integral_v<TType> && !std::is_same_v<std::remove_cv_t<TType>, bool> && !is_char_v<TType>;

    template <typename TType>
    requires is_integer_v<TType>
    constexpr bool convert(const TType& inType, Tag<bool>) {
        return inType != 0;
    }

#define CONVERT_TO_SIMPLE(type) \
    template <typename TType> \
    requires is_integer_v<TType> \
    constexpr type convert(const TType& inType, Tag<type>) { \
        return static_cast<type>(inType); \
    }

    CONVERT_TO_SIMPLE(char)
    CONVERT_TO_SIMPLE(unsigned char)
    CONVERT_TO_SIMPLE(signed char)
    CONVERT_TO_SIMPLE(wchar_t)
    CONVERT_TO_SIMPLE(char8)
    CONVERT_TO_SIMPLE(char16)
    CONVERT_TO_SIMPLE(char32)
    CONVERT_TO_SIMPLE(unsigned short)
    CONVERT_TO_SIMPLE(short)
    CONVERT_TO_SIMPLE(unsigned int)
    CONVERT_TO_SIMPLE(int)
    CONVERT_TO_SIMPLE(unsigned long)
    CONVERT_TO_SIMPLE(long)
    CONVERT_TO_SIMPLE(unsigned long long)
    CONVERT_TO_SIMPLE(long long)
    CONVERT_TO_SIMPLE(float)
    CONVERT_TO_SIMPLE(double)
    CONVERT_TO_SIMPLE(long double)

#undef CONVERT_TO_SIMPLE

    template <typename TType>
    requires is_integer_v<TType>
    constexpr std::string convert(const TType& inType, Tag<std::string>) {
        return std::to_string(inType);
    }

    template <typename TType>
    requires is_integer_v<TType>
    constexpr std::wstring convert(const TType& inType, Tag<std::wstring>) {
        return std::to_wstring(inType);
    }

    template <typename TType>
    requires is_integer_v<TType>
    constexpr std::u8string convert(const TType& inType, Tag<std::u8string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u8string{str.begin(), str.end()};
    }

    template <typename TType>
    requires is_integer_v<TType>
    constexpr std::u16string convert(const TType& inType, Tag<std::u16string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u16string{str.begin(), str.end()};
    }

    template <typename TType>
    requires is_integer_v<TType>
    constexpr std::u32string convert(const TType& inType, Tag<std::u32string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u32string{str.begin(), str.end()};
    }
}

// Floating point Conversions
namespace Convert {
    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr bool convert(const TType& inType, Tag<bool>) {
        return inType != 0.f;
    }

#define CONVERT_TO_SIMPLE(type) \
    template <typename TType> \
    requires std::is_floating_point_v<TType> \
    constexpr type convert(const TType& inType, Tag<type>) { \
        return static_cast<type>(inType); \
    }

    CONVERT_TO_SIMPLE(char)
    CONVERT_TO_SIMPLE(unsigned char)
    CONVERT_TO_SIMPLE(signed char)
    CONVERT_TO_SIMPLE(wchar_t)
    CONVERT_TO_SIMPLE(char8)
    CONVERT_TO_SIMPLE(char16)
    CONVERT_TO_SIMPLE(char32)
    CONVERT_TO_SIMPLE(unsigned short)
    CONVERT_TO_SIMPLE(short)
    CONVERT_TO_SIMPLE(unsigned int)
    CONVERT_TO_SIMPLE(int)
    CONVERT_TO_SIMPLE(unsigned long)
    CONVERT_TO_SIMPLE(long)
    CONVERT_TO_SIMPLE(unsigned long long)
    CONVERT_TO_SIMPLE(long long)
    CONVERT_TO_SIMPLE(float)
    CONVERT_TO_SIMPLE(double)
    CONVERT_TO_SIMPLE(long double)

#undef CONVERT_TO_SIMPLE

    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr std::string convert(const TType& inType, Tag<std::string>) {
        return std::to_string(inType);
    }

    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr std::wstring convert(const TType& inType, Tag<std::wstring>) {
        return std::to_wstring(inType);
    }

    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr std::u8string convert(const TType& inType, Tag<std::u8string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u8string{str.begin(), str.end()};
    }

    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr std::u16string convert(const TType& inType, Tag<std::u16string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u16string{str.begin(), str.end()};
    }

    template <typename TType>
    requires std::is_floating_point_v<TType>
    constexpr std::u32string convert(const TType& inType, Tag<std::u32string>) {
        auto str = Convert::to<std::string>(inType);
        return std::u32string{str.begin(), str.end()};
    }
}

// String Conversions
namespace Convert {
    constexpr bool convert(const std::string_view inType, Tag<bool>) { return inType == "true"; }
    constexpr bool convert(const std::wstring_view inType, Tag<bool>) { return inType == L"true"; }
    constexpr bool convert(const std::u8string_view inType, Tag<bool>) { return inType == u8"true"; }
    constexpr bool convert(const std::u16string_view inType, Tag<bool>) { return inType == u"true"; }
    constexpr bool convert(const std::u32string_view inType, Tag<bool>) { return inType == U"true"; }

    template <typename TTo, typename TChar>
    requires is_char_v<TChar> && is_convertible_v<TTo, std::basic_string_view<TChar>>
    constexpr TTo convert(const std::basic_string<TChar>& inType, Tag<TTo>) {
        return convert(std::basic_string_view<TChar>{inType}, Tag<TTo>{});
    }

    template <typename TTo, typename TChar>
    requires is_char_v<TChar> && is_convertible_v<TTo, std::basic_string_view<TChar>>
    constexpr TTo convert(const std::basic_string<TChar>& inType, UTF::Endian inEndian, Tag<TTo>) {
        return convert(std::basic_string_view<TChar>{inType}, inEndian, Tag<TTo>{});
    }

    template <typename TTo, typename TChar>
    requires is_char_v<TChar> && is_char_v<TTo>
    constexpr TTo convert(const std::basic_string_view<TChar> inType, Tag<TTo>) {
        return Convert::to<TTo>(inType.at(0));
    }

    template <typename TTo, typename TChar>
    requires fast_float::is_supported_char_type<TChar>::value && (fast_float::is_supported_integer_type<TTo>::value || fast_float::is_supported_float_type<TTo>::value) && (!is_char_v<TTo>) && (!std::is_same_v<TTo, bool>)
    constexpr TTo convert(const std::basic_string_view<TChar> inType, Tag<TTo>) {
        TTo to;
        fast_float::from_chars<TTo>(inType.data(), inType.data() + inType.size(), to);
        return to;
    }

    template <typename TChar>
    constexpr long double convert(const std::basic_string_view<TChar> inType, Tag<long double>) {
        double to;
        fast_float::from_chars(inType.data(), inType.data() + inType.size(), to);
        // Probably lose precision but it shouldn't matter much
        return static_cast<long double>(to);
    }

    template <typename TChar, typename TOtherChar>
    requires is_char_v<TChar> && is_char_v<TOtherChar>
    constexpr std::basic_string<TOtherChar> convert(const std::basic_string_view<TChar> inType, Tag<std::basic_string<TOtherChar>>) {
        // Fast path: they use the same size char type it can be copied directly
        if constexpr (sizeof(TChar) == sizeof(TOtherChar)) {
            return std::basic_string<TOtherChar>{inType.begin(), inType.end()};
        } else {
            std::basic_string<TOtherChar> str;
            str.reserve(inType.size());
            for (size_t i = 0; i < inType.size();) {
                const auto res = UTF::decodeUTF(inType, i);
                UTF::appendUTF(str, res.mCp);
                i += res.mLength;
            }
            return str;
        }
    }

    template <typename TChar, typename TOtherChar>
    requires is_char_v<TChar> && is_char_v<TOtherChar>
    constexpr std::basic_string<TOtherChar> convert(const std::basic_string_view<TChar> inType, UTF::Endian inEndian, Tag<std::basic_string<TOtherChar>>) {
        // Cant use the fast path if we need to switch endian
        if constexpr (sizeof(TChar) == sizeof(TOtherChar) && inEndian == UTF::Endian::NATIVE) {
            return std::basic_string<TOtherChar>{inType.begin(), inType.end()};
        } else {
            std::basic_string<TOtherChar> str;
            str.reserve(inType.size());
            for (size_t i = 0; i < inType.size();) {
                const auto res = UTF::decodeUTF(inType, i);
                UTF::appendUTF(str, res.mCp, inEndian);
                i += res.mLength;
            }
            return str;
        }
    }
}

// Array Conversions
namespace Convert {
    template <typename TChar, typename TType>
    requires is_char_v<TChar> && is_convertible_v<TType, std::basic_string_view<TChar>>
    constexpr TType convert(const TChar* inType, Tag<TType>) {
        return Convert::to<TType>(std::basic_string_view<TChar>(inType));
    }

    template <typename TChar, typename TType>
    requires is_char_v<TChar> && is_convertible_v<TType, std::basic_string_view<TChar>>
    constexpr TType convert(const TChar* inType, const size_t inCount, Tag<TType>) {
        return Convert::to<TType>(std::basic_string_view<TChar>(inType, inCount));
    }
}