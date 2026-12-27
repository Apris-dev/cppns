#pragma once

#include <concepts>
#include <functional>
#include <string>
#include <filesystem>

#include "cppns/util/conversions/Conversion.h"

#include "cppns/util/traits/Comparison.h"
#include "cppns/util/core/ErrorHandling.h"

namespace String {
    using Generic = std::string;
    using GenericView = std::string_view;
#ifdef __cpp_char8_t
    using UTF8 = std::u8string;
    using UTF8View = std::u8string_view;
#endif
    using UTF16 = std::u16string;
    using UTF16View = std::u16string_view;
    using UTF32 = std::u32string;
    using UTF32View = std::u32string_view;
}

namespace Error::String {
    // Generally only throws for single char values
    // Strings and Char arrays will automatically remove Invalid characters when added
    CREATE_ERROR_TYPE(NonASCIICharacter, "Added Non-ASCII Character Exception", "Tried to Add Non-ASCII character to CString!", Error::Runtime);
    CREATE_ERROR_TYPE(NonUCS2Character, "Added Non-UCS2 Character Exception", "Tried to Add Non-UCS2 character to CString!", Error::Runtime);
    CREATE_ERROR_TYPE(NonUCS4Character, "Added Non-UCS4 Character Exception", "Tried to Add Non-UCS4 character to CString!", Error::Runtime);
}

#ifdef __cpp_lib_ranges
#define STR_FIND_IF(c, func, ...) std::ranges::find_if(c, func)
#define STR_DISTANCE_IF(c, func, ...) std::ranges::distance(c.begin(), STR_FIND_IF(c, func, __VA_ARGS__))
#define STR_SORT(c) std::ranges::sort(c)
#else
#define STR_FIND_IF(c, func, ...) std::find_if(c.begin(), c.end(), func)
#define STR_DISTANCE_IF(c, func, ...) std::distance(c.begin(), STR_FIND_IF(c, func, __VA_ARGS__))
#define STR_SORT(c) std::sort(c.begin(), c.end())
#endif

#if USING_CXX23
#define STR_CONTAINS(c, x) c.contains(x)
#else
#define STR_CONTAINS(c, x) c.find(x) != npos
#endif

#define STR_CONTAINS_IF(c, func, ...) STR_FIND_IF(c, func, __VA_ARGS__) != c.end()

// Provides Weak UTF8 guarantee
// Non-UTF8 can still be added through direct data access like data() or get()
// But is unlikely to actually happen
struct CString {

    using TType = char;
    using Iterator = std::string::iterator;
    using ReverseIterator = std::string::reverse_iterator;
    using ConstIterator = std::string::const_iterator;
    using ConstReverseIterator = std::string::const_reverse_iterator;

    constexpr static auto npos = std::string::npos;

    constexpr_20 CString() = default;

    // Conversion Constructor
    template <typename... TArgs>
    requires Convert::is_convertible_v<std::string, TArgs...>
    constexpr_20 CString(TArgs&&... inType): mContainer(Convert::to<std::string>(std::forward<TArgs>(inType)...)) {
        UTF::removeInvalidUTF8(mContainer);
    }

    constexpr_20 CString(const std::string& inOtr): CString(std::string_view(inOtr)) {}

    constexpr_20 CString(const std::string_view inOtr): mContainer(inOtr) {
        UTF::removeInvalidUTF8(mContainer);
    }

#ifdef __cpp_char8_t
    CString(const std::filesystem::path& inPath): CString(inPath.u8string()) {}
#else
    CString(const std::filesystem::path& inPath): CString(inPath.string()) {}
#endif

    [[nodiscard]] constexpr_20 size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] constexpr_20 bool isEmpty() const {
        return mContainer.empty();
    }

    [[nodiscard]] constexpr_20 TType* data() { return mContainer.data(); }

    [[nodiscard]] constexpr_20 const TType* data() const { return mContainer.data(); }

    [[nodiscard]] constexpr_20 const TType* array() const { return mContainer.c_str(); }

    [[nodiscard]] constexpr_20 TType& top() {
        return mContainer.front();
    }

    [[nodiscard]] constexpr_20 const TType& top() const {
        return mContainer.front();
    }

    [[nodiscard]] constexpr_20 TType& bottom() {
        return mContainer.back();
    }

    [[nodiscard]] constexpr_20 const TType& bottom() const {
        return mContainer.back();
    }

    [[nodiscard]] constexpr_20 Iterator begin() noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] constexpr_20 ConstIterator begin() const noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] constexpr_20 ReverseIterator rbegin() noexcept {
        return mContainer.rbegin();
    }

    [[nodiscard]] constexpr_20 ConstReverseIterator rbegin() const noexcept {
        return mContainer.rbegin();
    }

    [[nodiscard]] constexpr_20 Iterator end() noexcept {
        return mContainer.end();
    }

    [[nodiscard]] constexpr_20 ConstIterator end() const noexcept {
        return mContainer.end();
    }

    [[nodiscard]] constexpr_20 ReverseIterator rend() noexcept {
        return mContainer.rend();
    }

    [[nodiscard]] constexpr_20 ConstReverseIterator rend() const noexcept {
        return mContainer.rend();
    }

    [[nodiscard]] constexpr_20 bool isValid(const size_t inIndex) const {
        return inIndex < getSize();
    }

    [[nodiscard]] constexpr_20 bool contains(const TType* inArray) const {
        return STR_CONTAINS(mContainer, inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] bool contains(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return STR_CONTAINS(mContainer, str);
    }
#endif

    [[nodiscard]] bool contains(const char16* inArray) const {
        const CString str{inArray};
        return STR_CONTAINS(mContainer, str.mContainer);
    }

    [[nodiscard]] bool contains(const char32* inArray) const {
        const CString str{inArray};
        return STR_CONTAINS(mContainer, str.mContainer);
    }

    [[nodiscard]] constexpr_20 bool contains(const TType& inObj) const {
        return STR_CONTAINS(mContainer, inObj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 bool contains(const char8& inObj) const {
        return STR_CONTAINS(mContainer, inObj);
    }
#endif

    [[nodiscard]] constexpr_20 bool contains(const char16& inObj) const {
        if (!UTF::isUCS2(inObj))
            return false;
        auto [bytes] = UTF::encodeUTF8(inObj);
        return contains(bytes);
    }

    [[nodiscard]] constexpr_20 bool contains(const char32& inObj) const {
        auto [bytes] = UTF::encodeUTF8(inObj);
        return contains(bytes);
    }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return STR_CONTAINS_IF(mContainer, inFunction);
    }

    template <typename... TOtherType>
    [[nodiscard]] constexpr_20 bool containsAll(const TOtherType*... inArrays) {
        bool res = true;
        ((res &= contains(inArrays)), ...);
        return res;
    }

    template <typename... TOtherType>
    requires std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>
    [[nodiscard]] constexpr_20 bool containsAll(const TOtherType&... inObj) {
        bool res = true;
        ((res &= contains(inObj)), ...);
        return res;
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 bool containsAll(const TFunc&... inFunctions) {
        bool res = true;
        ((res &= contains(inFunctions)), ...);
        return res;
    }

    template <typename... TOtherType>
    [[nodiscard]] constexpr_20 bool containsOne(const TOtherType*... inArrays) {
        bool res = false;
        ((res |= contains(inArrays)), ...);
        return res;
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] constexpr_20 bool containsOne(const TOtherType&... inObj) {
        bool res = false;
        ((res |= contains(inObj)), ...);
        return res;
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 bool containsOne(const TFunc&... inFunctions) {
        bool res = false;
        ((res |= contains(inFunctions)), ...);
        return res;
    }

    [[nodiscard]] constexpr_20 size_t find(const TType* inArray) const {
        return mContainer.find(inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] size_t find(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return mContainer.find(str);
    }
#endif

    [[nodiscard]] size_t find(const char16* inArray) const {
        const CString str{inArray};
        return mContainer.find(str.mContainer);
    }

    [[nodiscard]] size_t find(const char32* inArray) const {
        const CString str{inArray};
        return mContainer.find(str.mContainer);
    }

    [[nodiscard]] constexpr_20 size_t find(const TType& inObj) const {
        return mContainer.find(inObj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 size_t find(const char8& inObj) const {
        return mContainer.find(static_cast<char>(inObj));
    }
#endif

    [[nodiscard]] constexpr_20 size_t find(const char16& inObj) const {
        if (!UTF::isUCS2(inObj))
            return 0;
        auto [bytes] = UTF::encodeUTF8(inObj);
        return find(bytes);
    }

    [[nodiscard]] constexpr_20 size_t find(const char32& inObj) const {
        auto [bytes] = UTF::encodeUTF8(inObj);
        return find(bytes);
    }

    [[nodiscard]] size_t find(const std::function<bool(const TType&)>& inFunction) {
        return STR_DISTANCE_IF(mContainer, inFunction);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 size_t findFirst(const TFunc&... inFunctions) {
        auto func = [&](const auto& inObj) {
            bool res = false;
            ((res |= inFunctions(inObj)), ...);
            return res;
        };

        return find(func);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const TType* inArray) const {
        return mContainer.rfind(inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] size_t findLast(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return mContainer.rfind(str);
    }
#endif

    [[nodiscard]] size_t findLast(const char16* inArray) const {
        const CString str{inArray};
        return mContainer.rfind(str.mContainer);
    }

    [[nodiscard]] size_t findLast(const char32* inArray) const {
        const CString str{inArray};
        return mContainer.rfind(str.mContainer);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const TType& inObj) const {
        return mContainer.rfind(inObj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 size_t findLast(const char8& inObj) const {
        return mContainer.rfind(static_cast<char>(inObj));
    }
#endif

    [[nodiscard]] constexpr_20 size_t findLast(const char16& inObj) const {
        if (!UTF::isUCS2(inObj))
            return 0;
        auto [bytes] = UTF::encodeUTF8(inObj);
        return findLast(bytes);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const char32& inObj) const {
        auto [bytes] = UTF::encodeUTF8(inObj);
        return findLast(bytes);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 size_t findLast(const TFunc&... inFunctions) {
        auto func = [&](const auto& inObj) {
            bool res = false;
            ((res |= inFunctions(inObj)), ...);
            return res;
        };

        return DISTANCE_LAST_IF(mContainer, func);
    }

    [[nodiscard]] constexpr_20 TType& get(const size_t inIndex) {
        return mContainer[inIndex];
    }

    [[nodiscard]] constexpr_20 const TType& get(const size_t inIndex) const {
        return mContainer[inIndex];
    }

    [[nodiscard]] TType& operator[](const size_t inIndex) {
        return get(inIndex);
    }
    [[nodiscard]] const TType& operator[](const size_t inIndex) const {
        return get(inIndex);
    }

    constexpr_20 void resize(const size_t inAmt) {
        mContainer.resize(inAmt);
    }

    constexpr_20 void resize(const size_t inAmt, const std::function<TType(size_t)>& inFunc) {
        const size_t previousSize = getSize();
        mContainer.reserve(inAmt);
        for (size_t i = previousSize; i < inAmt; ++i) {
            mContainer.push_back(std::forward<TType>(inFunc(i)));
        }
        UTF::removeInvalidUTF8(mContainer);
    }

    constexpr_20 void reserve(const size_t inAmt) {
        mContainer.reserve(inAmt);
    }

    constexpr_20 TType& push() {
        mContainer.push_back(TType());
        return get(getSize() - 1);
    }

    constexpr_20 size_t push(const TType& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        mContainer.push_back(inObj);
        return getSize() - 1;
    }

#ifdef __cpp_char8_t
    constexpr_20 size_t push(const char8& inObj) {
        return push(static_cast<char>(inObj));
    }
#endif

    constexpr_20 size_t push(const char16& inObj) {
        if (!UTF::isUCS2(inObj))
            throw Error::String::NonUCS2Character();
        auto [bytes] = UTF::encodeUTF8(inObj);
        mContainer.push_back(bytes[0]);
        const size_t res = getSize() - 1;
        if (bytes[1] != '\0')
            mContainer.push_back(bytes[1]);
        return res;
    }

    constexpr_20 size_t push(const char32& inObj) {
        if (!UTF::isUCS4(inObj))
            throw Error::String::NonUCS4Character();
        auto [bytes] = UTF::encodeUTF8(inObj);
        mContainer.push_back(bytes[0]);
        const size_t res = getSize() - 1;
        if (bytes[1] != '\0')
            mContainer.push_back(bytes[1]);
        if (bytes[2] != '\0')
            mContainer.push_back(bytes[2]);
        if (bytes[3] != '\0')
            mContainer.push_back(bytes[3]);
        return res;
    }

    constexpr_20 size_t push(TType&& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        mContainer.push_back(inObj);
        return getSize() - 1;
    }

#ifdef __cpp_char8_t
    constexpr_20 size_t push(char8&& inObj) {
        return push(static_cast<char>(inObj));
    }
#endif

    constexpr_20 void push(const size_t inIndex, const TType& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        mContainer.insert(mContainer.begin() + inIndex, inObj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void push(const size_t inIndex, const char8& inObj) {
        push(inIndex, static_cast<char>(inObj));
    }
#endif

    constexpr_20 void push(const size_t inIndex, const char16& inObj) {
        if (!UTF::isUCS2(inObj))
            throw Error::String::NonUCS2Character();
        auto [bytes] = UTF::encodeUTF8(inObj);
        if (bytes[1] != '\0')
            mContainer.insert(mContainer.begin() + inIndex, bytes[1]);
        mContainer.insert(mContainer.begin() + inIndex, bytes[0]);
    }

    constexpr_20 void push(const size_t inIndex, const char32& inObj) {
        if (!UTF::isUCS4(inObj))
            throw Error::String::NonUCS4Character();
        auto [bytes] = UTF::encodeUTF8(inObj);
        if (bytes[3] != '\0')
            mContainer.insert(mContainer.begin() + inIndex, bytes[3]);
        if (bytes[2] != '\0')
            mContainer.insert(mContainer.begin() + inIndex, bytes[2]);
        if (bytes[1] != '\0')
            mContainer.insert(mContainer.begin() + inIndex, bytes[1]);
        mContainer.insert(mContainer.begin() + inIndex, bytes[0]);
    }

    constexpr_20 void push(const size_t inIndex, TType&& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        mContainer.insert(mContainer.begin() + inIndex, inObj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void push(const size_t inIndex, char8&& inObj) {
        push(inIndex, static_cast<char>(inObj));
    }
#endif

    constexpr_20 void replace(const size_t inIndex, const TType& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        popAt(inIndex);
        push(inIndex, inObj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void replace(const size_t inIndex, const char8& inObj) {
        replace(inIndex, static_cast<char>(inObj));
    }
#endif

    constexpr_20 void replace(const size_t inIndex, const char16& inObj) {
        if (!UTF::isUCS2(inObj))
            throw Error::String::NonUCS2Character();
        popAt(inIndex);
        push(inIndex, inObj);
    }

    constexpr_20 void replace(const size_t inIndex, const char32& inObj) {
        if (!UTF::isUCS4(inObj))
            throw Error::String::NonUCS4Character();
        popAt(inIndex);
        push(inIndex, inObj);
    }

    constexpr_20 void replace(const size_t inIndex, TType&& inObj) {
        if (!UTF::isASCII(inObj))
            throw Error::String::NonASCIICharacter();
        popAt(inIndex);
        push(inIndex, inObj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void replace(const size_t inIndex, char8&& inObj) {
        replace(inIndex, static_cast<char>(inObj));
    }
#endif

    constexpr_20 CString substr(const size_t inOffset, const size_t inCount = npos) const {
        return CString{mContainer.substr(inOffset, inCount)};
    }

    constexpr_20 void clear() {
        mContainer.clear();
    }

    constexpr_20 void pop() {
        mContainer.pop_back();
    }

    constexpr_20 void popAt(const size_t inIndex) {
        mContainer.erase(mContainer.begin() + inIndex);
    }

    constexpr_20 void eraseBefore(const size_t inPosition) {
        mContainer.erase(mContainer.begin(), mContainer.begin() + inPosition);
    }

    constexpr_20 void eraseBefore(const size_t inPosition, const size_t inCount) {
        mContainer.erase(mContainer.begin() + (inPosition - inCount), mContainer.begin() + inPosition);
    }

    constexpr_20 void eraseAfter(const size_t inPosition) {
        mContainer.erase(inPosition);
    }

    constexpr_20 void eraseAfter(const size_t inPosition, const size_t inCount) {
        mContainer.erase(inPosition, inCount);
    }

    constexpr_20 void erase(const TType* inArray) {
        mContainer.erase(mContainer.find(inArray), std::strlen(inArray));
    }

#ifdef __cpp_char8_t
    void erase(const char8* inArray) {
        auto* str = reinterpret_cast<const char*>(inArray);
        erase(str);
    }
#endif

    void erase(const char16* inArray) {
        mContainer.erase(find(inArray), std::char_traits<char16>::length(inArray) * sizeof(char16));
    }

    void erase(const char32* inArray) {
        mContainer.erase(find(inArray), std::char_traits<char32>::length(inArray) * sizeof(char32));
    }

    constexpr_20 void erase(const TType& inObj) {
        mContainer.erase(mContainer.find(inObj), 1);
    }

#ifdef __cpp_char8_t
    constexpr_20 void erase(const char8& inObj) {
        erase(reinterpret_cast<const char&>(inObj));
    }
#endif

    constexpr_20 void erase(const char16& inObj) {
        if (!UTF::isUCS2(inObj))
            return;
        auto [bytes] = UTF::encodeUTF8(inObj);
        erase(bytes);
    }

    constexpr_20 void erase(const char32& inObj) {
        auto [bytes] = UTF::encodeUTF8(inObj);
        erase(bytes);
    }

    constexpr_20 void sort() {
        STR_SORT(mContainer);
    }

    template <typename TFunc>
    constexpr_20 void sort(TFunc&& inFunc) {
        STR_SORT_F(mContainer, std::forward<TFunc>(inFunc));
    }

    constexpr_20 void transfer(CString& inOtr, const size_t inIndex) {
        // Prefer move, but copy if not available
        auto& obj = get(inIndex);
        inOtr.push(obj);
        popAt(inIndex);
    }

    constexpr_20 void append(const CString& inOtr) {
#ifdef __cpp_lib_containers_ranges
        mContainer.append_range(inOtr.mContainer);
#else
        mContainer.insert(mContainer.end(), inOtr.mContainer.begin(), inOtr.mContainer.end());
#endif
        UTF::removeInvalidUTF8(mContainer);
    }

    constexpr_20 void append(const TType* inArray) {
        std::string str = inArray;
        UTF::removeInvalidUTF8(str);
        mContainer.append(str);
    }

    constexpr_20 void append(const TType* inArray, const size_t inCount) {
        std::string str = {inArray, inCount};
        UTF::removeInvalidUTF8(str);
        mContainer.append(str);
    }

#ifdef __cpp_char8_t
    void append(const char8* inArray) {
        auto* str = reinterpret_cast<const char*>(inArray);
        append(str);
    }

    void append(const char8* inArray, const size_t inCount) {
        auto* str = reinterpret_cast<const char*>(inArray);
        append(str, inCount);
    }
#endif

    void append(const char16* inArray) {
        const CString str{inArray};
        mContainer.append(str.mContainer);
    }

    void append(const char16* inArray, const size_t inCount) {
        const CString str{inArray, inCount};
        mContainer.append(str.mContainer);
    }

    void append(const char32* inArray) {
        const CString str{inArray};
        mContainer.append(str.mContainer);
    }

    void append(const char32* inArray, const size_t inCount) {
        const CString str{inArray, inCount};
        mContainer.append(str.mContainer);
    }

    //TODO: default locale only does a-z to A-Z, but we cant rely on that for now

    // Gets a lowercase version of this string
    [[nodiscard]] CString getLower() const {
        CString otr = *this;
        otr.toLower();
        return otr;
    }

    // Transforms this string to lowercase
    void toLower() {
        if (isEmpty()) return;
        std::transform(mContainer.begin(), mContainer.end(), mContainer.begin(),
        [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
        });
    }

    // Gets an uppercase version of this string
    [[nodiscard]] CString getUpper() const {
        CString otr = *this;
        otr.toUpper();
        return otr;
    }

    // Transforms this string to uppercase
    void toUpper() {
        if (isEmpty()) return;
        std::transform(mContainer.begin(), mContainer.end(), mContainer.begin(),
        [](char c) {
            return c >= 'a' && c <= 'z' ? static_cast<char>(c - ('a' - 'A')) : c;
        });
    }

    // Gets an uppercase version of this string that is capitalized
    [[nodiscard]] CString getCapitalized() const {
        CString otr = *this;
        otr.toCapitalized();
        return otr;
    }

    // Capitalizes the string and lowercases the rest
    // If the first character cannot be capitalized, it will return a lowercase string
    void toCapitalized() {
        if (isEmpty()) return;
        toLower();
        char& c = get(0);
        c = c >= 'a' && c <= 'z' ? static_cast<char>(c - ('a' - 'A')) : c;
    }

    // Gets a version of this string with it's case flipped
    [[nodiscard]] CString getFlippedCase() const {
        CString otr = *this;
        otr.toFlippedCase();
        return otr;
    }

    // Transforms this string to flipped case
    void toFlippedCase() {
        if (isEmpty()) return;
        std::transform(mContainer.begin(), mContainer.end(), mContainer.begin(),
        [](char c) {
            if (c >= 'a' && c <= 'z')
                return static_cast<char>(c - ('a' - 'A'));
            if (c >= 'A' && c <= 'Z')
                return static_cast<char>(c + ('a' - 'A'));
            return c;
        });
    }

    constexpr_20 operator std::string() const noexcept {
        return mContainer;
    }

#ifdef __cpp_char8_t
    operator String::UTF8() const noexcept {
        return toUTF8();
    }
#endif

    operator String::UTF16() const noexcept {
        return toUTF16();
    }

    operator String::UTF32() const noexcept {
        return toUTF32();
    }

    constexpr_20 CString& operator+=(const CString& inOtr) noexcept {
        append(inOtr);
        return *this;
    }

    template <typename TChar>
    requires Convert::is_char_v<TChar>
    constexpr_20 CString& operator+=(const TChar& inOtr) noexcept {
        push(inOtr);
        return *this;
    }

    friend constexpr_20 CString operator+(const CString& fst, const CString& snd) noexcept {
        CString temp = fst;
        temp += snd;
        return temp;
    }

    template <typename TChar>
    requires Convert::is_char_v<TChar>
    friend constexpr_20 CString operator+(const CString& fst, const TChar& snd) noexcept {
        CString temp = fst;
        temp += snd;
        return temp;
    }

    friend constexpr_20 bool operator==(const CString& fst, const CString& snd) noexcept {
        return fst.mContainer == snd.mContainer;
    }

    friend constexpr_20 std::strong_ordering operator<=>(const CString& fst, const CString& snd) noexcept {
        return fst.mContainer <=> snd.mContainer;
    }

    friend constexpr_20 bool operator==(const CString& fst, const TType* snd) noexcept {
        return fst.mContainer == snd;
    }

    friend constexpr_20 std::strong_ordering operator<=>(const CString& fst, const TType* snd) noexcept {
        return fst.mContainer <=> snd;
    }

protected:
    std::string mContainer;
public:

#ifdef __cpp_char8_t
    [[nodiscard]] String::UTF8 toUTF8() const {
        return Convert::to<String::UTF8>(mContainer);
    }
#else
    [[nodiscard]] String::Generic toUTF8() const {
        return mContainer;
    }
#endif

    [[nodiscard]] String::UTF16 toUTF16(const UTF::Endian inEndian = UTF::Endian::NATIVE) const {
        return Convert::to<String::UTF16>(mContainer, inEndian);
    }

    [[nodiscard]] String::UTF32 toUTF32(const UTF::Endian inEndian = UTF::Endian::NATIVE) const {
        return Convert::to<String::UTF32>(mContainer, inEndian);
    }

    [[nodiscard]] std::filesystem::path toPath() const {
        return toUTF8();
    }

    template <std::same_as<CString> TCString, typename TType>
    requires Convert::is_convertible_v<std::string, TType>
    friend TCString convert(const TType& inType, Convert::Tag<TCString>) {
        return TCString{Convert::to<std::string>(inType)};
    }

    template <std::same_as<CString> TCString, typename TType>
    requires Convert::is_convertible_v<TType, std::string>
    friend TType convert(const TCString& inType, Convert::Tag<TType>) {
        return Convert::to<TType>(inType.mContainer);
    }

};

#undef STR_FIND_IF
#undef STR_DISTANCE_IF
#undef STR_SORT
#undef STR_CONTAINS_IF
#undef STR_CONTAINS
