#pragma once

#include <type_traits>
#include <utility>

#ifdef USING_CPPNS_IO_CORE
    #include "cppns/io/core/BinaryArchive.h"
    #include "cppns/io/core/StringArchive.h"
    #include "cppns/io/core/TextArchive.h"
#endif

#if !USING_MSVC
template <typename TType>
using ImplicitlyDefaultConstructible = std::__is_implicitly_default_constructible<TType>;
#else
template <typename TType>
using ImplicitlyDefaultConstructible = std::_Is_implicitly_default_constructible<TType>;
#endif
// To keep it simpler than the default std::pair, we rewrite it to be more usable.
// Not used internally in maps, just for Container use for implicit conversion and easy usage
template <typename TKeyType, typename TValueType>
struct TPair {

    using KeyType = TKeyType;
    using ValueType = TValueType;

    template <class TOtherKeyType = TKeyType, class TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_default_constructible<TOtherKeyType>, std::is_default_constructible<TOtherValueType>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<ImplicitlyDefaultConstructible<TOtherKeyType>, ImplicitlyDefaultConstructible<TOtherValueType>>)
#endif
    TPair()
    noexcept(std::is_nothrow_default_constructible_v<TOtherKeyType> && std::is_nothrow_default_constructible_v<TOtherValueType>) // strengthened
    : m_Pair() {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, const TOtherKeyType&>, std::is_constructible<TValueType, const TOtherValueType&>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<const TOtherKeyType&, TKeyType>, std::is_convertible<const TOtherValueType&, TValueType>>)
#endif
    TPair(const TPair<TOtherKeyType, TOtherValueType>& inPair)
    noexcept(std::is_nothrow_constructible_v<TKeyType, const TOtherKeyType&> && std::is_nothrow_constructible_v<TValueType, const TOtherValueType&>)
    : m_Pair(inPair.m_Pair.first, inPair.m_Pair.second) {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, TOtherKeyType>, std::is_constructible<TValueType, TOtherValueType>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<TOtherKeyType, TKeyType>, std::is_convertible<TOtherValueType, TValueType>>)
#endif
    TPair(TPair<TOtherKeyType, TOtherValueType>&& inPair)
    noexcept(std::is_nothrow_constructible_v<TKeyType, TOtherKeyType> && std::is_nothrow_constructible_v<TValueType, TOtherValueType>)
    : m_Pair(std::forward<TOtherKeyType>(inPair.m_Pair.first), std::forward<TOtherValueType>(inPair.m_Pair.second)) {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, const TOtherKeyType&>, std::is_constructible<TValueType, const TOtherValueType&>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<const TOtherKeyType&, TKeyType>, std::is_convertible<const TOtherValueType&, TValueType>>)
#endif
    TPair(const std::pair<TOtherKeyType, TOtherValueType>& inPair)
    noexcept(std::is_nothrow_constructible_v<TKeyType, const TOtherKeyType&> && std::is_nothrow_constructible_v<TValueType, const TOtherValueType&>)
    : m_Pair(inPair.m_Pair.first, inPair.m_Pair.second) {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, TOtherKeyType>, std::is_constructible<TValueType, TOtherValueType>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<TOtherKeyType, TKeyType>, std::is_convertible<TOtherValueType, TValueType>>)
#endif
    TPair(std::pair<TOtherKeyType, TOtherValueType>&& inPair)
    noexcept(std::is_nothrow_constructible_v<TKeyType, TOtherKeyType> && std::is_nothrow_constructible_v<TValueType, TOtherValueType>)
    : m_Pair(std::forward<TOtherKeyType>(inPair.m_Pair.first), std::forward<TOtherValueType>(inPair.m_Pair.second)) {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, const TOtherKeyType&>, std::is_constructible<TValueType, const TOtherValueType&>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<const TOtherKeyType&, TKeyType>, std::is_convertible<const TOtherValueType&, TValueType>>)
#endif
    TPair(const TOtherKeyType& fst, const TOtherValueType& snd)
    noexcept(std::is_nothrow_constructible_v<TKeyType, const TOtherKeyType&> && std::is_nothrow_constructible_v<TValueType, const TOtherValueType&>)
    : m_Pair(fst, snd) {}

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_constructible<TKeyType, TOtherKeyType>, std::is_constructible<TValueType, TOtherValueType>>
#ifdef __cpp_conditional_explicit
    constexpr explicit(!std::conjunction_v<std::is_convertible<TOtherKeyType, TKeyType>, std::is_convertible<TOtherValueType, TValueType>>)
#endif
    TPair(TOtherKeyType&& fst, TOtherValueType&& snd)
    noexcept(std::is_nothrow_constructible_v<TKeyType, TOtherKeyType> && std::is_nothrow_constructible_v<TValueType, TOtherValueType>)
    : m_Pair(std::forward<TOtherKeyType>(fst), std::forward<TOtherValueType>(snd)) {}

    operator std::pair<TKeyType, TValueType>() const {
        return m_Pair;
    }

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_assignable<TKeyType&, const TOtherKeyType&>, std::is_assignable<TValueType&, const TOtherValueType&>>
    TPair& operator=(const TPair<TOtherKeyType, TOtherValueType>& inOtr)
    noexcept(std::is_nothrow_assignable_v<TKeyType&, const TOtherKeyType&> && std::is_nothrow_assignable_v<TValueType&, const TOtherValueType&>) {
        m_Pair.first = inOtr.m_Pair.first;
        m_Pair.second = inOtr.m_Pair.second;
        return *this;
    }

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_assignable<TKeyType&, TOtherKeyType>, std::is_assignable<TValueType&, TOtherValueType>>
    TPair& operator=(TPair<TOtherKeyType, TOtherValueType>&& inOtr)
    noexcept(std::is_nothrow_assignable_v<TKeyType&, TOtherKeyType> && std::is_nothrow_assignable_v<TValueType&, TOtherValueType>) {
        m_Pair.first = std::forward<TOtherKeyType>(inOtr.m_Pair.first);
        m_Pair.second = std::forward<TOtherValueType>(inOtr.m_Pair.second);
        return *this;
    }

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_assignable<TKeyType&, const TOtherKeyType&>, std::is_assignable<TValueType&, const TOtherValueType&>>
    TPair& operator=(const std::pair<TOtherKeyType, TOtherValueType>& inOtr)
    noexcept(std::is_nothrow_assignable_v<TKeyType&, const TOtherKeyType&> && std::is_nothrow_assignable_v<TValueType&, const TOtherValueType&>) {
            m_Pair.first = inOtr.m_Pair.first;
            m_Pair.second = inOtr.m_Pair.second;
            return *this;
    }

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    requires std::conjunction_v<std::is_assignable<TKeyType&, TOtherKeyType>, std::is_assignable<TValueType&, TOtherValueType>>
    TPair& operator=(std::pair<TOtherKeyType, TOtherValueType>&& inOtr)
    noexcept(std::is_nothrow_assignable_v<TKeyType&, TOtherKeyType> && std::is_nothrow_assignable_v<TValueType&, TOtherValueType>) {
            m_Pair.first = std::forward<TOtherKeyType>(inOtr.m_Pair.first);
            m_Pair.second = std::forward<TOtherValueType>(inOtr.m_Pair.second);
            return *this;
    }

    template <class TOtherKeyType, class TOtherValueType>
    friend constexpr bool operator==(const TPair& lhs, const TPair<TOtherKeyType, TOtherValueType>& rhs) {
        return lhs.m_Pair.first == rhs.m_Pair.first && lhs.m_Pair.second == rhs.m_Pair.second;
    }

    template <class TOtherKeyType, class TOtherValueType>
    friend constexpr bool operator==(const TPair& lhs, const std::pair<TOtherKeyType, TOtherValueType>& rhs) {
        return lhs.m_Pair.first == rhs.m_Pair.first && lhs.m_Pair.second == rhs.m_Pair.second;
    }

    constexpr auto& first() { return m_Pair.first; }
    constexpr const auto& first() const { return m_Pair.first; }
    auto& key() { return m_Pair.first; }
    const auto& key() const { return m_Pair.first; }
    auto& index() { return m_Pair.first; }
    const auto& index() const { return m_Pair.first; }

    constexpr auto& second() { return m_Pair.second; }
    constexpr const auto& second() const { return m_Pair.second; }
    auto& value() { return m_Pair.second; }
    const auto& value() const { return m_Pair.second; }
    auto& object() { return m_Pair.second; }
    const auto& object() const { return m_Pair.second; }

#ifdef USING_CPPNS_IO_CORE
    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TPair& inValue) {
        inArchive >> inValue.first();
        inArchive >> inValue.second();
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TPair& inValue) {
        inArchive << inValue.first();
        inArchive << inValue.second();
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TPair& inValue) {
        inArchive >> inValue.first();
        inArchive >> inValue.second();
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TPair& inValue) {
        inArchive << inValue.first();
        inArchive << inValue.second();
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TPair& inValue) {
        inArchive >> inValue.first();
        inArchive >> inValue.second();
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TPair& inValue) {
        inArchive << inValue.first();
        inArchive << inValue.second();
        return inArchive;
    }
#endif

private:

    std::pair<TKeyType, TValueType> m_Pair;

    template<typename, typename>
    friend struct TPair;
};

template <typename TKeyType, typename TValueType>
TPair(const std::pair<TKeyType, TValueType>&) -> TPair<TKeyType, TValueType>;

template <typename TKeyType, typename TValueType>
TPair(std::pair<TKeyType, TValueType>&&) -> TPair<TKeyType, TValueType>;

template <typename TKeyType, typename TValueType>
TPair(const TKeyType& fst, const TValueType& snd) -> TPair<TKeyType, TValueType>;
