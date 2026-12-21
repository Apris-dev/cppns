#pragma once

#include <concepts>
#include <functional>
#include <string>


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
    constexpr_20 CString(TArgs... inType): m_Container(Convert::to<std::string>(std::forward<TArgs>(inType)...)) {
        UTF::removeInvalidUTF8(m_Container);
    }

    constexpr_20 CString(const std::string& otr): CString(std::string_view(otr)) {}

    constexpr_20 CString(const std::string_view otr): m_Container(otr) {
        UTF::removeInvalidUTF8(m_Container);
    }

#ifdef __cpp_char8_t
    CString(const std::filesystem::path& path): CString(path.u8string()) {}
#else
    CString(const std::filesystem::path& path): CString(path.string()) {}
#endif

    [[nodiscard]] constexpr_20 size_t getSize() const {
        return m_Container.size();
    }

    [[nodiscard]] constexpr_20 bool isEmpty() const {
        return m_Container.empty();
    }

    [[nodiscard]] constexpr_20 TType* data() { return m_Container.data(); }

    [[nodiscard]] constexpr_20 const TType* data() const { return m_Container.data(); }

    [[nodiscard]] constexpr_20 const TType* array() const { return m_Container.c_str(); }

    [[nodiscard]] constexpr_20 TType& top() {
        return m_Container.front();
    }

    [[nodiscard]] constexpr_20 const TType& top() const {
        return m_Container.front();
    }

    [[nodiscard]] constexpr_20 TType& bottom() {
        return m_Container.back();
    }

    [[nodiscard]] constexpr_20 const TType& bottom() const {
        return m_Container.back();
    }

    [[nodiscard]] constexpr_20 Iterator begin() noexcept {
        return m_Container.begin();
    }

    [[nodiscard]] constexpr_20 ConstIterator begin() const noexcept {
        return m_Container.begin();
    }

    [[nodiscard]] constexpr_20 ReverseIterator rbegin() noexcept {
        return m_Container.rbegin();
    }

    [[nodiscard]] constexpr_20 ConstReverseIterator rbegin() const noexcept {
        return m_Container.rbegin();
    }

    [[nodiscard]] constexpr_20 Iterator end() noexcept {
        return m_Container.end();
    }

    [[nodiscard]] constexpr_20 ConstIterator end() const noexcept {
        return m_Container.end();
    }

    [[nodiscard]] constexpr_20 ReverseIterator rend() noexcept {
        return m_Container.rend();
    }

    [[nodiscard]] constexpr_20 ConstReverseIterator rend() const noexcept {
        return m_Container.rend();
    }

    [[nodiscard]] constexpr_20 bool isValid(const size_t index) const {
        return index < getSize();
    }

    [[nodiscard]] constexpr_20 bool contains(const TType* inArray) const {
        return STR_CONTAINS(m_Container, inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] bool contains(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return STR_CONTAINS(m_Container, str);
    }
#endif

    [[nodiscard]] bool contains(const char16* inArray) const {
        const CString str{inArray};
        return STR_CONTAINS(m_Container, str.m_Container);
    }

    [[nodiscard]] bool contains(const char32* inArray) const {
        const CString str{inArray};
        return STR_CONTAINS(m_Container, str.m_Container);
    }

    [[nodiscard]] constexpr_20 bool contains(const TType& obj) const {
        return STR_CONTAINS(m_Container, obj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 bool contains(const char8& obj) const {
        return STR_CONTAINS(m_Container, obj);
    }
#endif

    [[nodiscard]] constexpr_20 bool contains(const char16& obj) const {
        if (!UTF::isUCS2(obj))
            return false;
        auto [bytes] = UTF::encodeUTF8(obj);
        return contains(bytes);
    }

    [[nodiscard]] constexpr_20 bool contains(const char32& obj) const {
        auto [bytes] = UTF::encodeUTF8(obj);
        return contains(bytes);
    }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return STR_CONTAINS_IF(m_Container, inFunction);
    }

    template <typename... TOtherType>
    [[nodiscard]] constexpr_20 bool containsAll(const TOtherType*... inArrays) {
        bool res = true;
        ((res &= contains(inArrays)), ...);
        return res;
    }

    template <typename... TOtherType>
    requires std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>
    [[nodiscard]] constexpr_20 bool containsAll(const TOtherType&... obj) {
        bool res = true;
        ((res &= contains(obj)), ...);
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
    [[nodiscard]] constexpr_20 bool containsOne(const TOtherType&... obj) {
        bool res = false;
        ((res |= contains(obj)), ...);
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
        return m_Container.find(inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] size_t find(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return m_Container.find(str);
    }
#endif

    [[nodiscard]] size_t find(const char16* inArray) const {
        const CString str{inArray};
        return m_Container.find(str.m_Container);
    }

    [[nodiscard]] size_t find(const char32* inArray) const {
        const CString str{inArray};
        return m_Container.find(str.m_Container);
    }

    [[nodiscard]] constexpr_20 size_t find(const TType& obj) const {
        return m_Container.find(obj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 size_t find(const char8& obj) const {
        return m_Container.find(obj);
    }
#endif

    [[nodiscard]] constexpr_20 size_t find(const char16& obj) const {
        if (!UTF::isUCS2(obj))
            return 0;
        auto [bytes] = UTF::encodeUTF8(obj);
        return find(bytes);
    }

    [[nodiscard]] constexpr_20 size_t find(const char32& obj) const {
        auto [bytes] = UTF::encodeUTF8(obj);
        return find(bytes);
    }

    [[nodiscard]] size_t find(const std::function<bool(const TType&)>& inFunction) {
        return STR_DISTANCE_IF(m_Container, inFunction);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 size_t findFirst(const TFunc&... inFunctions) {
        auto func = [&](const auto& obb) {
            bool res = false;
            ((res |= inFunctions(obb)), ...);
            return res;
        };

        return find(func);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const TType* inArray) const {
        return m_Container.rfind(inArray);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] size_t findLast(const char8* inArray) const {
        auto* str = reinterpret_cast<const char*>(inArray);
        return m_Container.rfind(str);
    }
#endif

    [[nodiscard]] size_t findLast(const char16* inArray) const {
        const CString str{inArray};
        return m_Container.rfind(str.m_Container);
    }

    [[nodiscard]] size_t findLast(const char32* inArray) const {
        const CString str{inArray};
        return m_Container.rfind(str.m_Container);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const TType& obj) const {
        return m_Container.rfind(obj);
    }

#ifdef __cpp_char8_t
    [[nodiscard]] constexpr_20 size_t findLast(const char8& obj) const {
        return m_Container.rfind(obj);
    }
#endif

    [[nodiscard]] constexpr_20 size_t findLast(const char16& obj) const {
        if (!UTF::isUCS2(obj))
            return 0;
        auto [bytes] = UTF::encodeUTF8(obj);
        return findLast(bytes);
    }

    [[nodiscard]] constexpr_20 size_t findLast(const char32& obj) const {
        auto [bytes] = UTF::encodeUTF8(obj);
        return findLast(bytes);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] constexpr_20 size_t findLast(const TFunc&... inFunctions) {
        auto func = [&](const auto& obb) {
            bool res = false;
            ((res |= inFunctions(obb)), ...);
            return res;
        };

        return DISTANCE_LAST_IF(m_Container, func);
    }

    [[nodiscard]] constexpr_20 TType& get(const size_t index) {
        return m_Container[index];
    }

    [[nodiscard]] constexpr_20 const TType& get(const size_t index) const {
        return m_Container[index];
    }

    [[nodiscard]] TType& operator[](const size_t index) {
        return get(index);
    }
    [[nodiscard]] const TType& operator[](const size_t index) const {
        return get(index);
    }

    constexpr_20 void resize(const size_t amt) {
        m_Container.resize(amt);
    }

    constexpr_20 void resize(const size_t amt, const std::function<TType(size_t)>& func) {
        const size_t previousSize = getSize();
        m_Container.reserve(amt);
        for (size_t i = previousSize; i < amt; ++i) {
            m_Container.push_back(std::forward<TType>(func(i)));
        }
        UTF::removeInvalidUTF8(m_Container);
    }

    constexpr_20 void reserve(const size_t amt) {
        m_Container.reserve(amt);
    }

    constexpr_20 TType& push() {
        m_Container.push_back(TType());
        return get(getSize() - 1);
    }

    constexpr_20 size_t push(const TType& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        m_Container.push_back(obj);
        return getSize() - 1;
    }

#ifdef __cpp_char8_t
    constexpr_20 size_t push(const char8& obj) {
        return push(static_cast<const char&>(obj));
    }
#endif

    constexpr_20 size_t push(const char16& obj) {
        if (!UTF::isUCS2(obj))
            throw Error::String::NonUCS2Character();
        auto [bytes] = UTF::encodeUTF8(obj);
        m_Container.push_back(bytes[0]);
        const size_t res = getSize() - 1;
        if (bytes[1] != '\0')
            m_Container.push_back(bytes[1]);
        return res;
    }

    constexpr_20 size_t push(const char32& obj) {
        if (!UTF::isUCS4(obj))
            throw Error::String::NonUCS4Character();
        auto [bytes] = UTF::encodeUTF8(obj);
        m_Container.push_back(bytes[0]);
        const size_t res = getSize() - 1;
        if (bytes[1] != '\0')
            m_Container.push_back(bytes[1]);
        if (bytes[2] != '\0')
            m_Container.push_back(bytes[2]);
        if (bytes[3] != '\0')
            m_Container.push_back(bytes[3]);
        return res;
    }

    constexpr_20 size_t push(TType&& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        m_Container.push_back(std::move(obj));
        return getSize() - 1;
    }

#ifdef __cpp_char8_t
    constexpr_20 size_t push(char8&& obj) {
        return push(static_cast<char&&>(obj));
    }
#endif

    constexpr_20 void push(const size_t index, const TType& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        m_Container.insert(m_Container.begin() + index, obj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void push(const size_t index, const char8& obj) {
        push(index, static_cast<const char&>(obj));
    }
#endif

    constexpr_20 void push(const size_t index, const char16& obj) {
        if (!UTF::isUCS2(obj))
            throw Error::String::NonUCS2Character();
        auto [bytes] = UTF::encodeUTF8(obj);
        if (bytes[1] != '\0')
            m_Container.insert(m_Container.begin() + index, bytes[1]);
        m_Container.insert(m_Container.begin() + index, bytes[0]);
    }

    constexpr_20 void push(const size_t index, const char32& obj) {
        if (!UTF::isUCS4(obj))
            throw Error::String::NonUCS4Character();
        auto [bytes] = UTF::encodeUTF8(obj);
        if (bytes[3] != '\0')
            m_Container.insert(m_Container.begin() + index, bytes[3]);
        if (bytes[2] != '\0')
            m_Container.insert(m_Container.begin() + index, bytes[2]);
        if (bytes[1] != '\0')
            m_Container.insert(m_Container.begin() + index, bytes[1]);
        m_Container.insert(m_Container.begin() + index, bytes[0]);
    }

    constexpr_20 void push(const size_t index, TType&& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        m_Container.insert(m_Container.begin() + index, std::move(obj));
    }

#ifdef __cpp_char8_t
    constexpr_20 void push(const size_t index, char8&& obj) {
        push(index, static_cast<char&&>(obj));
    }
#endif

    constexpr_20 void replace(const size_t index, const TType& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        popAt(index);
        push(index, obj);
    }

#ifdef __cpp_char8_t
    constexpr_20 void replace(const size_t index, const char8& obj) {
        replace(index, static_cast<const char&>(obj));
    }
#endif

    constexpr_20 void replace(const size_t index, const char16& obj) {
        if (!UTF::isUCS2(obj))
            throw Error::String::NonUCS2Character();
        popAt(index);
        push(index, obj);
    }

    constexpr_20 void replace(const size_t index, const char32& obj) {
        if (!UTF::isUCS4(obj))
            throw Error::String::NonUCS4Character();
        popAt(index);
        push(index, obj);
    }

    constexpr_20 void replace(const size_t index, TType&& obj) {
        if (!UTF::isASCII(obj))
            throw Error::String::NonASCIICharacter();
        popAt(index);
        push(index, std::move(obj));
    }

#ifdef __cpp_char8_t
    constexpr_20 void replace(const size_t index, char8&& obj) {
        replace(index, static_cast<char&&>(obj));
    }
#endif

    constexpr_20 CString substr(const size_t inOffset, const size_t inCount = npos) const {
        return CString{m_Container.substr(inOffset, inCount)};
    }

    constexpr_20 void clear() {
        m_Container.clear();
    }

    constexpr_20 void pop() {
        m_Container.pop_back();
    }

    constexpr_20 void popAt(const size_t index) {
        m_Container.erase(m_Container.begin() + index);
    }

    constexpr_20 void eraseBefore(const size_t inPosition) {
        m_Container.erase(m_Container.begin(), m_Container.begin() + inPosition);
    }

    constexpr_20 void eraseBefore(const size_t inPosition, const size_t inCount) {
        m_Container.erase(m_Container.begin() + (inPosition - inCount), m_Container.begin() + inPosition);
    }

    constexpr_20 void eraseAfter(const size_t inPosition) {
        m_Container.erase(inPosition);
    }

    constexpr_20 void eraseAfter(const size_t inPosition, const size_t inCount) {
        m_Container.erase(inPosition, inCount);
    }

    constexpr_20 void erase(const TType* inArray) {
        m_Container.erase(m_Container.find(inArray), std::strlen(inArray));
    }

#ifdef __cpp_char8_t
    void erase(const char8* inArray) {
        auto* str = reinterpret_cast<const char*>(inArray);
        erase(str);
    }
#endif

    void erase(const char16* inArray) {
        m_Container.erase(find(inArray), std::char_traits<char16>::length(inArray) * sizeof(char16));
    }

    void erase(const char32* inArray) {
        m_Container.erase(find(inArray), std::char_traits<char32>::length(inArray) * sizeof(char32));
    }

    constexpr_20 void erase(const TType& obj) {
        m_Container.erase(m_Container.find(obj), 1);
    }

#ifdef __cpp_char8_t
    constexpr_20 void erase(const char8& obj) {
        erase(reinterpret_cast<const char&>(obj));
    }
#endif

    constexpr_20 void erase(const char16& obj) {
        if (!UTF::isUCS2(obj))
            return;
        auto [bytes] = UTF::encodeUTF8(obj);
        erase(bytes);
    }

    constexpr_20 void erase(const char32& obj) {
        auto [bytes] = UTF::encodeUTF8(obj);
        erase(bytes);
    }

    constexpr_20 void sort() {
        STR_SORT(m_Container);
    }

    template <typename Func>
    constexpr_20 void sort(Func&& func) {
        STR_SORT_F(m_Container, std::forward<Func>(func));
    }

    constexpr_20 void transfer(CString& otr, const size_t index) {
        // Prefer move, but copy if not available
        auto& obj = get(index);
        otr.push(std::move(obj));
        popAt(index);
    }

    constexpr_20 void append(const CString& otr) {
#ifdef __cpp_lib_containers_ranges
        m_Container.append_range(otr.m_Container);
#else
        m_Container.insert(m_Container.end(), otr.m_Container.begin(), otr.m_Container.end());
#endif
        UTF::removeInvalidUTF8(m_Container);
    }

    constexpr_20 void append(const TType* inArray) {
        std::string str = inArray;
        UTF::removeInvalidUTF8(str);
        m_Container.append(str);
    }

    constexpr_20 void append(const TType* inArray, const size_t inCount) {
        std::string str = {inArray, inCount};
        UTF::removeInvalidUTF8(str);
        m_Container.append(str);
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
        m_Container.append(str.m_Container);
    }

    void append(const char16* inArray, const size_t inCount) {
        const CString str{inArray, inCount};
        m_Container.append(str.m_Container);
    }

    void append(const char32* inArray) {
        const CString str{inArray};
        m_Container.append(str.m_Container);
    }

    void append(const char32* inArray, const size_t inCount) {
        const CString str{inArray, inCount};
        m_Container.append(str.m_Container);
    }

    //TODO: default locale only does a-z to A-Z, but we cant rely on that for now

    // Gets a lowercase version of this string
    CString getLower() const {
        CString otr = *this;
        otr.toLower();
        return otr;
    }

    // Transforms this string to lowercase
    void toLower() {
        if (isEmpty()) return;
        std::transform(m_Container.begin(), m_Container.end(), m_Container.begin(),
        [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
        });
    }

    // Gets an uppercase version of this string
    CString getUpper() const {
        CString otr = *this;
        otr.toUpper();
        return otr;
    }

    // Transforms this string to uppercase
    void toUpper() {
        if (isEmpty()) return;
        std::transform(m_Container.begin(), m_Container.end(), m_Container.begin(),
        [](char c) {
            return c >= 'a' && c <= 'z' ? static_cast<char>(c - ('a' - 'A')) : c;
        });
    }

    // Gets an uppercase version of this string that is capitalized
    CString getCapitalized() const {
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
    CString getFlippedCase() const {
        CString otr = *this;
        otr.toFlippedCase();
        return otr;
    }

    // Transforms this string to flipped case
    void toFlippedCase() {
        if (isEmpty()) return;
        std::transform(m_Container.begin(), m_Container.end(), m_Container.begin(),
        [](char c) {
            if (c >= 'a' && c <= 'z')
                return static_cast<char>(c - ('a' - 'A'));
            if (c >= 'A' && c <= 'Z')
                return static_cast<char>(c + ('a' - 'A'));
            return c;
        });
    }

    constexpr_20 operator std::string() const noexcept {
        return m_Container;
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

    constexpr_20 CString& operator+=(const CString& otr) noexcept {
        append(otr);
        return *this;
    }

    template <typename TChar>
    requires Convert::is_char_v<TChar>
    constexpr_20 CString& operator+=(const TChar& otr) noexcept {
        push(otr);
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
        return fst.m_Container == snd.m_Container;
    }

    friend constexpr_20 std::strong_ordering operator<=>(const CString& fst, const CString& snd) noexcept {
        return fst.m_Container <=> snd.m_Container;
    }

    friend constexpr_20 bool operator==(const CString& fst, const TType* snd) noexcept {
        return fst.m_Container == snd;
    }

    friend constexpr_20 std::strong_ordering operator<=>(const CString& fst, const TType* snd) noexcept {
        return fst.m_Container <=> snd;
    }

protected:
    std::string m_Container;
public:

#ifdef __cpp_char8_t
    String::UTF8 toUTF8() const {
        return Convert::to<String::UTF8>(m_Container);
    }
#else
    String::Generic toUTF8() const {
        return m_Container;
    }
#endif

    String::UTF16 toUTF16(const UTF::Endian inEndian = UTF::Endian::NATIVE) const {
        return Convert::to<String::UTF16>(m_Container, inEndian);
    }

    String::UTF32 toUTF32(const UTF::Endian inEndian = UTF::Endian::NATIVE) const {
        return Convert::to<String::UTF32>(m_Container, inEndian);
    }

    std::filesystem::path toPath() const {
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
        return Convert::to<TType>(inType.m_Container);
    }

};

#undef STR_FIND_IF
#undef STR_DISTANCE_IF
#undef STR_SORT
#undef STR_CONTAINS_IF
#undef STR_CONTAINS
