#pragma once

#include <memory>
#include "Common.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TType>
struct TUnique {

    constexpr_23 TUnique(std::unique_ptr<TType, sstl::delayed_deleter<TType>>&& inPtr) noexcept
    : m_Ptr(std::move(inPtr)) {}

    constexpr_23 TUnique() noexcept {
        // If not default constructible, default to nullptr
        if constexpr (std::is_default_constructible_v<TType>) {
            m_Ptr = std::unique_ptr<TType, sstl::delayed_deleter<TType>>(new TType(), sstl::delayed_deleter<TType>(&sstl::delete_impl<TType>));
            if constexpr (sstl::is_initializable_v<TType>) {
                m_Ptr->init();
            }
        }
    }

    constexpr_23 TUnique(std::nullptr_t) noexcept {}

    constexpr_23 TUnique& operator=(std::nullptr_t) noexcept {
        m_Ptr = nullptr;
        return *this;
    }

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 explicit TUnique(TOtherType* inPtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(inPtr, sstl::delayed_deleter<TOtherType>(&sstl::delete_impl<TOtherType>)) {}

    template <typename... TArgs>
    requires std::conjunction_v<
        std::negation<std::is_null_pointer<std::decay_t<TArgs>>>...,
        std::negation<sstl::is_managed<TArgs>>...
    >
    constexpr_23 explicit TUnique(TArgs&&... inArgs) noexcept {
        m_Ptr = std::unique_ptr<TType, sstl::delayed_deleter<TType>>(new TType(std::forward<TArgs>(inArgs)...), sstl::delayed_deleter<TType>(&sstl::delete_impl<TType>));
        if constexpr (sstl::is_initializable_v<TType>) {
            m_Ptr->init();
        }
    }

    template <typename TChildType,
        std::enable_if_t<std::is_base_of_v<TType, TChildType>, int> = 0
    >
    constexpr_23 explicit TUnique(TChildType&& inObj) noexcept {
        m_Ptr = std::unique_ptr<TType, sstl::delayed_deleter<TType>>(new TChildType(std::forward<TChildType>(inObj)), sstl::delayed_deleter<TType>(&sstl::delete_impl<TType>));
        if constexpr (sstl::is_initializable_v<TType>) {
            m_Ptr->init();
        }
    }

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TUnique(const TUnique<TOtherType>&) = delete;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TUnique(TUnique<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(std::move(inOtr.m_Ptr)) {}

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TUnique& operator=(const TUnique<TOtherType>& inOtr) = delete;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 TUnique& operator=(TUnique<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
    noexcept {
#endif
        this->m_Ptr = std::move(inOtr.m_ptr);
        return *this;
    }

    // Releases ownership of the pointer, in this case it will be destroyed
    void destroy() noexcept {
        m_Ptr.reset();
    }

    template <typename TOtherType>
    constexpr_23 TOtherType* staticCast() const noexcept {
        return static_cast<TOtherType*>(this->m_Ptr.get());
    }

    template <typename TOtherType>
    constexpr_23 TOtherType* dynamicCast() const noexcept {
        return dynamic_cast<TOtherType*>(this->m_Ptr.get());
    }

    template <typename TOtherType>
    constexpr_23 TOtherType* reinterpretCast() const noexcept {
        return reinterpret_cast<TOtherType*>(this->m_Ptr.get());
    }

    template <typename TOtherType>
    constexpr_23 TOtherType* constCast() const noexcept {
        return const_cast<TOtherType*>(this->m_Ptr.get());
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
    constexpr_23 friend bool operator<(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() < snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator<(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst < snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator<=(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() <= snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator<=(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst <= snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator>(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() > snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator>(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst > snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator>=(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() >= snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator>=(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst >= snd;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    constexpr_23 friend bool operator==(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() == snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator==(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst == snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator==(const TUnique& fst, const void* snd) noexcept {
        return fst.get() == snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator==(const void* fst, const TUnique& snd) noexcept {
        return snd == fst;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator!=(const TUnique& fst, const TOtherType& snd) noexcept {
        return fst.get() != snd.get();
    }

    template <typename TOtherType,
        std::enable_if_t<!sstl::is_managed<TOtherType>::value, int> = 0
    >
    constexpr_23 friend bool operator!=(const TUnique& fst, const TOtherType& snd) noexcept {
        return *fst != snd;
    }

    // Compare raw pointer
    constexpr_23 friend bool operator!=(const TUnique& fst, const void* snd) noexcept {
        return fst.get() != snd;
    }

    // Compare raw pointer
    friend bool operator!=(const void* fst, const TUnique& snd) noexcept {
        return snd != fst;
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TUnique& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TUnique& inValue) {
        inArchive << *inValue.get();
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TUnique& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TUnique& inValue) {
        inArchive << *inValue.get();
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TUnique& inValue) {
        inArchive >> *inValue.get();
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TUnique& inValue) {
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

    std::unique_ptr<TType, sstl::delayed_deleter<TType>> m_Ptr = nullptr;

};

template <typename TType>
struct TUnfurled<TUnique<TType>> {
    using Type = TType;
    constexpr static bool isManaged = true;
    constexpr static auto get = &TUnique<TType>::get;

    template <typename TOtherType = TType, typename... TArgs>
    requires std::is_convertible_v<TOtherType*, TType*>
    constexpr_23 static TUnique<TType> create(TArgs&&... inArgs)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
    noexcept {
#endif
        return TUnique<TOtherType>(std::forward<TArgs>(inArgs)...);
    }
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<typename TType>
struct std::hash<TUnique<TType>> {
    size_t operator()(const TUnique<TType>& obj) const noexcept {
        std::hash<std::unique_ptr<TType>> ptrHash;
        return ptrHash(obj.m_Ptr);
    }
};
#endif

// Template argument deduction for input of a single type
template <typename TType>
TUnique(TType) -> TUnique<TType>;