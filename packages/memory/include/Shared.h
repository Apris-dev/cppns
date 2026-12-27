#pragma once

#include <memory>
#include "Common.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename>
struct TWeak;

template <typename TType>
struct TShared {

    constexpr_23 TShared(const std::shared_ptr<TType>& inPtr) noexcept
    : m_Ptr(inPtr) {}

    constexpr_23 TShared(std::shared_ptr<TType>&& inPtr) noexcept
    : m_Ptr(std::move(inPtr)) {}

    template <typename TOtherType>
    constexpr_23 TShared(const TWeak<TOtherType>& inShared) noexcept;

    template <typename TOtherType>
    constexpr_23 TShared(const std::weak_ptr<TOtherType>& inShared) noexcept
    : m_Ptr(inShared) {}

    constexpr_23 TShared() noexcept {
        // If not default constructible, default to nullptr
        if constexpr (std::is_default_constructible_v<TType>) {
            m_Ptr = std::shared_ptr<TType>(new TType(), sstl::deleter<TType>());
            if constexpr (sstl::is_initializable_v<TType>) {
                m_Ptr->init();
            }
        }
    }

    constexpr_23 TShared(std::nullptr_t) noexcept {}

    constexpr_23 TShared& operator=(std::nullptr_t) noexcept {
        m_Ptr = nullptr;
        return *this;
    }

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 explicit TShared(TOtherType* inPtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(inPtr, sstl::deleter<TType>()) {}

    // prefer init because SharedFrom works there
    template <typename... TArgs>
    requires std::conjunction_v<
        std::negation<std::is_null_pointer<std::decay_t<TArgs>>>...,
        std::negation<sstl::is_managed<TArgs>>...
    >
    constexpr_23 explicit TShared(TArgs&&... inArgs) noexcept {
        m_Ptr = std::shared_ptr<TType>(new TType(std::forward<TArgs>(inArgs)...), sstl::deleter<TType>());
        if constexpr (sstl::is_initializable_v<TType>) {
            m_Ptr->init();
        }
    }

    template <typename TChildType,
        std::enable_if_t<std::is_base_of_v<TType, TChildType>, int> = 0
    >
    constexpr_23 explicit TShared(TChildType&& inObj) noexcept {
        m_Ptr = std::shared_ptr<TType>(new TChildType(std::forward<TChildType>(inObj)), sstl::deleter<TType>());
        if constexpr (sstl::is_initializable_v<TType>) {
            m_Ptr->init();
        }
    }

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TShared(const TShared<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    constexpr_23 TShared(const TShared& inOtr) noexcept
    : m_Ptr(inOtr.m_Ptr) {}

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TShared(TShared<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(std::move(inOtr.m_Ptr)) {}

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TShared& operator=(const TShared<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    constexpr_23 TShared& operator=(const TShared& inOtr) noexcept = default;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TShared& operator=(TShared<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
    noexcept {
#endif
        this->m_Ptr = std::move(inOtr.m_Ptr);
        return *this;
    }

    [[nodiscard]] size_t count() const noexcept {
        return m_Ptr.use_count();
    }

    // Releases ownership of the pointer, note the object will not be destroyed unless all other shared pointers are
    void destroy() noexcept {
        m_Ptr.reset();
    }

    template <typename TOtherType>
    constexpr_23 TShared<TOtherType> staticCast() const noexcept {
        return TShared<TOtherType>{std::static_pointer_cast<TOtherType, TType>(this->m_Ptr)};
    }

    template <typename TOtherType>
    constexpr_23 TShared<TOtherType> dynamicCast() const noexcept {
        return TShared<TOtherType>{std::dynamic_pointer_cast<TOtherType, TType>(this->m_Ptr)};
    }

    template <typename TOtherType>
    constexpr_23 TShared<TOtherType> reinterpretCast() const noexcept {
        return TShared<TOtherType>{std::reinterpret_pointer_cast<TOtherType, TType>(this->m_Ptr)};
    }

    template <typename TOtherType>
    constexpr_23 TShared<TOtherType> constCast() const noexcept {
        return TShared<TOtherType>{std::const_pointer_cast<TOtherType, TType>(this->m_Ptr)};
    }

    constexpr_23 TType* operator->() const noexcept {
        return m_Ptr.get();
    }

    constexpr_23 TType& operator*() const noexcept {
        return *m_Ptr.get();
    }

    constexpr_23 TType* get() const noexcept { return m_Ptr.get(); }

    constexpr_23 operator bool() const noexcept {
        return static_cast<bool>(m_Ptr);
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator<(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() < snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator<(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst < snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator<=(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() <= snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator<=(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst <= snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator>(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() > snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator>(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst > snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator>=(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() >= snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator>=(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst >= snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator==(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() == snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator==(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst == snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator==(const TShared& fst, const void* snd) noexcept {
        return fst.get() == snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator==(const void* fst, const TShared& snd) noexcept {
        return snd == fst;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator!=(const TShared& fst, const TOtherType& snd) noexcept {
        return fst.get() != snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator!=(const TShared& fst, const TOtherType& snd) noexcept {
        return *fst != snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator!=(const TShared& fst, const void* snd) noexcept {
        return fst.get() != snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator!=(const void* fst, const TShared& snd) noexcept {
        return snd != fst;
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TShared& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TShared& inValue) {
        inArchive << *inValue.get();
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TShared& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TShared& inValue) {
        inArchive << *inValue.get();
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TShared& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TShared& inValue) {
        inArchive << *inValue.get();
        return inArchive;
    }

private:

    template <typename>
    friend struct TUnique;

    template <typename>
    friend struct TShared;

    template <typename>
    friend struct TWeak;

    template <typename>
    friend struct TFrail;

    std::shared_ptr<TType> m_Ptr = nullptr;

};

template <typename TType>
struct TUnfurled<TShared<TType>> {
    using Type = TType;
    constexpr static bool isManaged = true;
    constexpr static auto get = &TShared<TType>::get;

    template <typename TOtherType = TType, typename... TArgs>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 static TShared<TType> create(TArgs&&... inArgs)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
    noexcept {
#endif
        return TShared<TOtherType>(std::forward<TArgs>(inArgs)...);
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<typename TType>
struct std::hash<TShared<TType>> {
    size_t operator()(const TShared<TType>& obj) const noexcept {
        std::hash<std::shared_ptr<TType>> ptrHash;
        return ptrHash(obj.m_Ptr);
    }
};
#endif

// Template argument deduction for input of a single type
template <typename TType>
TShared(TType) -> TShared<TType>;