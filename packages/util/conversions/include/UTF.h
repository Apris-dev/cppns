#pragma once

#include <bit>
#include <string>

namespace UTF {

    // Convert lowercase to cppns standard
    enum class Endian : uint8 {
#ifdef __cpp_lib_endian
        LITTLE = static_cast<uint8>(std::endian::little),
        BIG = static_cast<uint8>(std::endian::big),
        NATIVE = static_cast<uint8>(std::endian::native)
#else
        LITTLE = 0,
        BIG = 1,
    #if USING_MSVC // Windows: assume little endian
        NATIVE = LITTLE
    #else
        // GCC/Clang check for byte order macros, if they don't exist, assume little endian
        #if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
            NATIVE = BIG
        #else
            NATIVE = LITTLE
        #endif
    #endif
#endif
    };

    enum class Format : uint8 {
        NONE,
        UTF8,
        UTF16LE,
        UTF16BE,
        UTF32LE,
        UTF32BE
    };

    template <Format TFormat>
    using AsString = decltype([] {
        if constexpr (TFormat == Format::NONE)
            return std::string{};
        else if constexpr (TFormat == Format::UTF8)
            return std::u8string{};
        else if constexpr (TFormat == Format::UTF16LE || TFormat == Format::UTF16BE)
            return std::u16string{};
        else
            return std::u32string{};
    }());

    template <typename TChar>
    constexpr static TChar swapBytes(const TChar c) noexcept {
        return c;
    }

    template <>
    constexpr wchar_t swapBytes<wchar_t>(const wchar_t c) noexcept {
#if USING_WINDOWS
        return static_cast<char16>((c << 8) | (c >> 8));
#else
        return ((c & 0x000000FFu) << 24) | ((c & 0x0000FF00u) << 8) |
               ((c & 0x00FF0000u) >> 8)  | ((c & 0xFF000000u) >> 24);
#endif
    }

    template <>
    constexpr char16 swapBytes<char16>(const char16 c) noexcept {
        return static_cast<char16>((c << 8) | (c >> 8));
    }

    template <>
    constexpr char32 swapBytes<char32>(const char32 c) noexcept {
        return ((c & 0x000000FFu) << 24) | ((c & 0x0000FF00u) << 8) |
               ((c & 0x00FF0000u) >> 8)  | ((c & 0xFF000000u) >> 24);
    }

    // Gives back the unit in the byte order we want, swapping only if the machine's own order is different.
    template <typename TType>
    constexpr static TType toEndian(TType c, const Endian inEndian) noexcept {
        if (inEndian == Endian::NATIVE)
            return c;
        return swapBytes(c);
    }

    constexpr static char32 ReplacementChar = 0xFFFD;

    // A lead char is when the first char in a codepoint
    // In the case of ASCII, it is also the only char
    // lo and hi are the ranges that are possible for the second byte
    template <typename TSize>
    struct LeadCharInfo {
        size_t mLength;
        TSize mLo, mHi;
    };

    constexpr static LeadCharInfo<uint8> classifyLeadChar(const uint8 inB0) noexcept {
        if (inB0 < 0x80)
            return {.mLength = 1, .mLo = 0x80, .mHi = 0xBF};
        if (inB0 < 0xC2)
            return {.mLength = 0, .mLo = 0, .mHi = 0};
        if (inB0 <= 0xDF)
            return {.mLength = 2, .mLo = 0x80, .mHi = 0xBF};
        if (inB0 == 0xE0)
            return {.mLength = 3, .mLo = 0xA0, .mHi = 0xBF};
        if (inB0 == 0xED)
            return {.mLength = 3, .mLo = 0x80, .mHi = 0x9F};
        if (inB0 <= 0xEF)
            return {.mLength = 3, .mLo = 0x80, .mHi = 0xBF};
        if (inB0 == 0xF0)
            return {.mLength = 4, .mLo = 0x90, .mHi = 0xBF};
        if (inB0 == 0xF4)
            return {.mLength = 4, .mLo = 0x80, .mHi = 0x8F};
        if (inB0 <= 0xF3)
            return {.mLength = 4, .mLo = 0x80, .mHi = 0xBF};
        return {.mLength = 0, .mLo = 0, .mHi = 0};
    }

    constexpr static LeadCharInfo<uint16> classifyLeadChar16(const uint16 inB0) noexcept {
        if (inB0 < 0xD800 || inB0 > 0xDFFF)
            return {.mLength = 1, .mLo = 0, .mHi = 0};
        if (inB0 <= 0xDBFF)
            return {.mLength = 2, .mLo = 0xDC00, .mHi = 0xDFFF};
        return {.mLength = 0, .mLo = 0, .mHi = 0};
    }

    constexpr static bool isASCII(const char c) noexcept {
        return classifyLeadChar(c).mLength == 1;
    }

    constexpr static bool isUCS2(const char16 c) noexcept {
        return classifyLeadChar16(c).mLength <= 2;
    }

    constexpr static bool isUCS4(const char32 inCp) noexcept {
        return inCp <= 0x10FFFF && (inCp < 0xD800 || inCp > 0xDFFF);
    }

    template <typename TChar>
    constexpr static void appendUTF(std::basic_string<TChar>& outString, char32 inCp, [[maybe_unused]] const Endian inEndian = Endian::NATIVE) {
        if (!isUCS4(inCp)) inCp = ReplacementChar;

        if (inCp < 0x80) {
            outString.push_back(static_cast<TChar>(inCp));
        } else if (inCp < 0x800) {
            outString.push_back(static_cast<TChar>(0xC0 | (inCp >> 6)));
            outString.push_back(static_cast<TChar>(0x80 | (inCp & 0x3F)));
        } else if (inCp < 0x10000) {
            outString.push_back(static_cast<TChar>(0xE0 | (inCp >> 12)));
            outString.push_back(static_cast<TChar>(0x80 | ((inCp >> 6) & 0x3F)));
            outString.push_back(static_cast<TChar>(0x80 | (inCp & 0x3F)));
        } else {
            outString.push_back(static_cast<TChar>(0xF0 | (inCp >> 18)));
            outString.push_back(static_cast<TChar>(0x80 | ((inCp >> 12) & 0x3F)));
            outString.push_back(static_cast<TChar>(0x80 | ((inCp >> 6) & 0x3F)));
            outString.push_back(static_cast<TChar>(0x80 | (inCp & 0x3F)));
        }
    }

    template <>
    constexpr void appendUTF<char16>(std::basic_string<char16>& outString, char32 inCp, const Endian inEndian) {
        if (!isUCS4(inCp)) inCp = ReplacementChar;

        if (inCp < 0x10000) {
            outString.push_back(toEndian(static_cast<char16>(inCp), inEndian));
        } else {
            inCp -= 0x10000;
            outString.push_back(toEndian(static_cast<char16>(0xD800 | (inCp >> 10)), inEndian));
            outString.push_back(toEndian(static_cast<char16>(0xDC00 | (inCp & 0x3FF)), inEndian));
        }
    }

    template <>
    constexpr void appendUTF<char32>(std::basic_string<char32>& outString, char32 inCp, const Endian inEndian) {
        if (!isUCS4(inCp)) inCp = ReplacementChar;
        outString.push_back(toEndian(inCp, inEndian));
    }

    template <>
    constexpr void appendUTF<wchar_t>(std::basic_string<wchar_t>& outString, char32 inCp, const Endian inEndian) {
#if USING_WINDOWS
        if (!isUCS4(inCp)) inCp = ReplacementChar;

        if (inCp < 0x10000) {
            outString.push_back(toEndian(static_cast<char16>(inCp), inEndian));
        } else {
            inCp -= 0x10000;
            outString.push_back(toEndian(static_cast<char16>(0xD800 | (inCp >> 10)), inEndian));
            outString.push_back(toEndian(static_cast<char16>(0xDC00 | (inCp & 0x3FF)), inEndian));
        }
#else
        if (!isUCS4(inCp)) inCp = ReplacementChar;
        outString.push_back(toEndian(inCp, inEndian));
#endif
    }

    // Result of decode
    struct DecodeResult {
        char32 mCp;
        size_t mLength;
        bool mValid;
    };

    // Decodes UTF8 into a UTF32 char, assumes std::string_view contains UTF8
    // If non-UTF8 is present, it is replaced with 'ReplacementChar' and marked as invalid
    template <typename TChar>
    constexpr static DecodeResult decodeUTF(const std::basic_string_view<TChar> inStr, const size_t i) {
        if (i >= inStr.size())
                return {.mCp = ReplacementChar, .mLength = 0, .mValid = false};

        const auto b0 = static_cast<unsigned char>(inStr[i]);
        const auto [length, lo, hi] = classifyLeadChar(b0);

        if (length == 0)
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        if (length == 1)
            return {.mCp = b0, .mLength = 1, .mValid = true};

        // Keep the useful bits of the first byte (the rest just says the length).
        char32 cp = b0 & (0x7F >> length);

        for (size_t k = 1; k < length; ++k) {
            if (i + k >= inStr.size())
                return {.mCp = ReplacementChar, .mLength = k, .mValid = false};

            const auto b = static_cast<unsigned char>(inStr[i + k]);

            if (!(k == 1 ? b >= lo && b <= hi : (b & 0xC0) == 0x80))
                return {.mCp = ReplacementChar, .mLength = k, .mValid = false};

            // Add this byte's 6 bits
            cp = (cp << 6) | (b & 0x3F);
        }

        return {.mCp = cp, .mLength = length, .mValid = true};
    }

    // Decodes UTF16 into a UTF32 char
    template <>
    constexpr DecodeResult decodeUTF<char16>(const std::basic_string_view<char16> s, const size_t i) {
        if (i >= s.size())
            return {.mCp = ReplacementChar, .mLength = 0, .mValid = false};

        const char16 b0 = s[i];
        const auto info = classifyLeadChar16(b0);

        // Invalid
        if (info.mLength == 0)
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // Codepoint fits inside the 2 bytes, ie: not surrogate
        if (info.mLength == 1)
            return {.mCp = b0, .mLength = 1, .mValid = true};

        // First half with no second half
        if (i + 1 >= s.size())
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // First half and second half cannot fit together
        const char16 second = s[i + 1];
        if (second < info.mLo || second > info.mHi)
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // Add the two halves together
        const char32 cp = 0x10000 + ((static_cast<char32>(b0) - 0xD800) << 10)
                                    + (static_cast<char32>(second) - 0xDC00);

        return {.mCp = cp, .mLength = 2, .mValid = true};
    }

    template <>
    constexpr DecodeResult decodeUTF<char32>(const std::basic_string_view<char32> s, const size_t i) {
        if (i >= s.size())
            return {.mCp = ReplacementChar, .mLength = 0, .mValid = false};

        const char32 cp = s[i];
        if (!isUCS4(cp))
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        return {.mCp = cp, .mLength = 1, .mValid = true};
    }

    template <>
    constexpr DecodeResult decodeUTF<wchar_t>(const std::basic_string_view<wchar_t> s, const size_t i) {
#if USING_WINDOWS
        if (i >= s.size())
            return {.mCp = ReplacementChar, .mLength = 0, .mValid = false};

        const char16 b0 = s[i];
        const auto info = classifyLeadChar16(b0);

        // Invalid
        if (info.mLength == 0)
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // Codepoint fits inside the 2 bytes, ie: not surrogate
        if (info.mLength == 1)
            return {.mCp = b0, .mLength = 1, .mValid = true};

        // First half with no second half
        if (i + 1 >= s.size())
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // First half and second half cannot fit together
        const char16 second = s[i + 1];
        if (second < info.mLo || second > info.mHi)
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        // Add the two halves together
        const char32 cp = 0x10000 + ((static_cast<char32>(b0) - 0xD800) << 10)
                                    + (static_cast<char32>(second) - 0xDC00);

        return {.mCp = cp, .mLength = 2, .mValid = true};
#else
        if (i >= s.size())
            return {.mCp = ReplacementChar, .mLength = 0, .mValid = false};

        const char32 cp = s[i];
        if (!isUCS4(cp))
            return {.mCp = ReplacementChar, .mLength = 1, .mValid = false};

        return {.mCp = cp, .mLength = 1, .mValid = true};
#endif
    }

    struct EncodedChar {
        char mBytes[5];
    };

    constexpr static EncodedChar encodeUTF8(const char32& inCp) noexcept {
        if (inCp < 0x80)
            return {static_cast<char>(inCp)};
        if (inCp < 0x800)
            return {static_cast<char>(0xC0 | (inCp >> 6)),
                static_cast<char>(0x80 | (inCp & 0x3F)),
                '\0'};
        if (inCp < 0x10000)
            return {static_cast<char>(0xE0 | (inCp >> 12)),
                static_cast<char>(0x80 | ((inCp >> 6) & 0x3F)),
                static_cast<char>(0x80 | (inCp & 0x3F)),
                '\0'};

        return {static_cast<char>(0xF0 | (inCp >> 18)),
            static_cast<char>(0x80 | ((inCp >> 12) & 0x3F)),
            static_cast<char>(0x80 | ((inCp >> 6) & 0x3F)),
            static_cast<char>(0x80 | (inCp & 0x3F)),
            '\0'};
    }

    constexpr static EncodedChar encodeUTF8(const char16& inCp) noexcept {
        return encodeUTF8(static_cast<char32>(inCp));
    }

    // Remove invalid UTF8
    template <typename TChar>
    constexpr static void removeInvalidUTF8(std::basic_string<TChar>& s) noexcept {
        const size_t n = s.size();
        // where we read from and where the next good byte goes
        size_t r = 0, w = 0;

        while (r < n) {
            const DecodeResult ch = decodeUTF<TChar>(s, r);

            if (ch.mValid) {
                // Only copy if something was deleted
                if (w != r)
                    for (size_t k = 0; k < ch.mLength; ++k)
                        s[w + k] = s[r + k];
                w += ch.mLength;
            }
            // Continue reading past regardless of validity
            r += ch.mLength;
        }

        // Cut off the leftover tail
        s.resize(w);
    }
}
