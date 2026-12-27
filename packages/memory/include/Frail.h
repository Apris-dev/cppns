#pragma once

#include "cppns/memory/Common.h"
#include "cppns/util/core/InitializerList.h"
#include "cppns/memory/Weak.h"
#include "cppns/memory/Unique.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TType>
struct TFrail {

    TFrail(const TWeak<TType>& inPtr) noexcept
    : m_Ptr(inPtr.m_ptr.lock().get()) {}

    TFrail(const std::weak_ptr<TType>& inPtr) noexcept
    : m_Ptr(inPtr.lock().get()) {}

    template <typename TOtherType>
    TFrail(const TShared<TOtherType>& inShared) noexcept
    : m_Ptr(inShared.m_ptr.get()) {}

    template <typename TOtherType>
    TFrail(const std::shared_ptr<TOtherType>& inShared) noexcept
    : m_Ptr(inShared.get()) {}

    template <typename TOtherType>
    TFrail(const TUnique<TOtherType>& inUnique) noexcept
    : m_Ptr(inUnique.m_ptr.get()) {}

    template <typename TOtherType>
    TFrail(const std::unique_ptr<TOtherType>& inUnique) noexcept
    : m_Ptr(inUnique.get()) {}

    TFrail() = default;

    TFrail(TType* inPtr): m_Ptr(inPtr) {}

    TFrail(std::nullptr_t) noexcept {}

    TFrail& operator=(std::nullptr_t) noexcept {
        m_Ptr = nullptr;
        return *this;
    }

    template <typename TOtherType>
    TFrail(const TFrail<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    TFrail(const TFrail& inOtr) noexcept = default;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TFrail(TFrail<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(std::move(inOtr.m_ptr)) {}

    template <typename TOtherType>
    TFrail& operator=(const TFrail<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    TFrail& operator=(const TFrail& inOtr) noexcept = default;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TFrail& operator=(TFrail<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
noexcept {
#endif
        this->m_Ptr = std::move(inOtr.m_ptr);
        return *this;
    }

    template <typename TOtherType>
    TFrail<TOtherType> staticCast() const noexcept {
        return TFrail<TOtherType>{static_cast<TOtherType*>(m_Ptr)};
    }

    template <typename TOtherType>
    TFrail<TOtherType> dynamicCast() const noexcept {
        return TFrail<TOtherType>{dynamic_cast<TOtherType*>(m_Ptr)};
    }

    template <typename TOtherType>
    TFrail<TOtherType> reinterpretCast() const noexcept {
        return TFrail<TOtherType>{reinterpret_cast<TOtherType*>(m_Ptr)};
    }

    template <typename TOtherType>
    TFrail<TOtherType> constCast() const noexcept {
        return TFrail<TOtherType>{const_cast<TOtherType*>(m_Ptr)};
    }

    TType* operator->() const noexcept {
        return m_Ptr;
    }

    TType& operator*() const noexcept {
        return *m_Ptr;
    }

    TType* get() const noexcept { return m_Ptr; }

    operator bool() const noexcept {
        return m_Ptr != nullptr;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator<(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() < snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator<=(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() <= snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator>(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() > snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator>=(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() >= snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator==(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() == snd.get();
    }

    // Compare raw pointer
    friend bool operator==(const TFrail& fst, const void* snd) noexcept {
        return fst.get() == snd;
    }

    // Compare raw pointer
    friend bool operator==(const void* fst, const TFrail& snd) noexcept {
        return snd == fst;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator!=(const TFrail& fst, const TOtherType& snd) noexcept {
        return fst.get() != snd.get();
    }

    // Compare raw pointer
    friend bool operator!=(const TFrail& fst, const void* snd) noexcept {
        return fst.get() != snd;
    }

    // Compare raw pointer
    friend bool operator!=(const void* fst, const TFrail& snd) noexcept {
        return snd != fst;
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TFrail& inValue) {
    inArchive >> inValue.m_Ptr;
    return inArchive;
}

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TFrail& inValue) {
    inArchive << inValue.m_Ptr;
    return inArchive;
}

    friend CStringReader& operator>>(CStringReader& inArchive, TFrail& inValue) {
    inArchive >> inValue.m_Ptr;
    return inArchive;
}

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TFrail& inValue) {
    inArchive << inValue.m_Ptr;
    return inArchive;
}

    friend CTextReader& operator>>(CTextReader& inArchive, TFrail& inValue) {
    inArchive >> inValue.m_Ptr;
    return inArchive;
}

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TFrail& inValue) {
    inArchive << inValue.m_Ptr;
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

    TType* m_Ptr = nullptr;
};

template <typename TType>
struct TUnfurled<TFrail<TType>> {
    using Type = TType;
    constexpr static bool isManaged = true;
    constexpr static auto get = &TFrail<TType>::get;
};

template <typename TType>
TFrail(TUnique<TType>) -> TFrail<typename sstl::EnforceConvertible<TType>::Type>;

template <typename TType>
TFrail(TShared<TType>) -> TFrail<typename sstl::EnforceConvertible<TType>::Type>;

template <typename TType>
TFrail(TWeak<TType>) -> TFrail<typename sstl::EnforceConvertible<TType>::Type>;

#ifndef USING_CPPNS_IO_ARCHIVE
template<typename TType>
struct std::hash<TFrail<TType>> {
    size_t operator()(const TFrail<TType>& obj) const noexcept {
        std::hash<TType*> ptrHash;
        return ptrHash(obj.m_Ptr);
    }
};
#endif