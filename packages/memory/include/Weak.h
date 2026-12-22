#pragma once

#include "Common.h"
#include "Shared.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TType>
struct TWeak {

    TWeak(const std::weak_ptr<TType>& inPtr) noexcept
    : m_Ptr(inPtr) {}

    TWeak(std::weak_ptr<TType>&& inPtr) noexcept
    : m_Ptr(std::move(inPtr)) {}

    template <typename TOtherType>
    TWeak(const TShared<TOtherType>& inShared) noexcept
    : m_Ptr(inShared.m_ptr) {}

    template <typename TOtherType>
    TWeak(const std::shared_ptr<TOtherType>& inShared) noexcept
    : m_Ptr(inShared) {}

    TWeak() = default;

    TWeak(std::nullptr_t) noexcept {}

    TWeak& operator=(std::nullptr_t) noexcept {
        m_Ptr.reset();
        return *this;
    }

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TWeak(const TWeak<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    TWeak(const TWeak& inOtr) noexcept
    : m_Ptr(inOtr.m_Ptr) {}

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TWeak(TWeak<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
    noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>)
#else
    noexcept
#endif
    : m_Ptr(std::move(inOtr.m_ptr)) {}

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TWeak& operator=(const TWeak<TOtherType>& inOtr) = delete;

    /*
     * Allow copies of same type
     */

    TWeak& operator=(const TWeak& inOtr) noexcept = default;

    template <typename TOtherType = TType>
    requires std::is_convertible_v<TOtherType*, TType*>
    TWeak& operator=(TWeak<TOtherType>&& inOtr)
#ifdef __cpp_lib_is_nothrow_convertible
noexcept(std::is_nothrow_convertible_v<TOtherType*, TType*>) {
#else
noexcept {
#endif
        this->m_Ptr = std::move(inOtr.m_ptr);
        return *this;
    }

    // Resets weak pointer to an empty state, since this pointer has no ownership it will no destroy any objects
    void destroy() noexcept {
        m_Ptr.reset();
    }

    template <typename TOtherType>
    TShared<TOtherType> staticCast() const noexcept {
        if (auto ptr = m_Ptr.lock()) {
            return TShared<TOtherType>{std::static_pointer_cast<TOtherType, TType>(ptr)};
        }
        return nullptr;
    }

    template <typename TOtherType>
    TShared<TOtherType> dynamicCast() const noexcept {
        if (auto ptr = m_Ptr.lock()) {
            return TShared<TOtherType>{std::dynamic_pointer_cast<TOtherType, TType>(ptr)};
        }
        return nullptr;
    }

    template <typename TOtherType>
    TShared<TOtherType> reinterpretCast() const noexcept {
        if (auto ptr = m_Ptr.lock()) {
            return TShared<TOtherType>{std::reinterpret_pointer_cast<TOtherType, TType>(ptr)};
        }
        return nullptr;
    }

    template <typename TOtherType>
    TShared<TOtherType> constCast() const noexcept {
        if (auto ptr = m_Ptr.lock()) {
            return TShared<TOtherType>{std::const_pointer_cast<TOtherType, TType>(ptr)};
        }
        return nullptr;
    }

    // Workaround for not being able to reference TWeak from TShared
    operator std::shared_ptr<TType>() const noexcept {
        return m_Ptr.lock();
    }

    operator TShared<TType>() const noexcept {
        return TShared<TType>{m_Ptr.lock()};
    }

    TShared<TType> operator->() const noexcept {
        return TShared<TType>{m_Ptr.lock()};
    }

    TShared<TType> operator*() const noexcept {
        return TShared<TType>{m_Ptr.lock()};
    }

    TShared<TType> get() const noexcept { return TShared<TType>{m_Ptr.lock()}; }

    operator bool() const noexcept {
        return !m_Ptr.expired();
    }

    friend bool operator<(const TWeak& fst, const TWeak& snd) noexcept {
        return fst.m_Ptr.owner_before(snd.m_Ptr);
    }

    friend bool operator<=(const TWeak& fst, const TWeak& snd) noexcept {
        return !snd.m_Ptr.owner_before(fst.m_Ptr);
    }

    friend bool operator>(const TWeak& fst, const TWeak& snd) noexcept {
        return snd.m_Ptr.owner_before(fst.m_Ptr);
    }

    friend bool operator>=(const TWeak& fst, const TWeak& snd) noexcept {
        return !fst.m_Ptr.owner_before(snd.m_Ptr);
    }

    // TODO: c++26 owner_equal c++26 owner_hash
    friend bool operator==(const TWeak& fst, const TWeak& snd) noexcept {
        return !fst.m_Ptr.owner_before(snd.m_Ptr) &&
            !snd.m_Ptr.owner_before(fst.m_Ptr);
    }

    // Compare raw pointer
    friend bool operator==(const TWeak& fst, const void* snd) noexcept {
        auto ptr = fst.m_Ptr.lock();
        return ptr && ptr.get() == snd;
    }

    // Compare raw pointer
    friend bool operator==(const void* fst, const TWeak& snd) noexcept {
        return snd == fst;
    }

    friend bool operator!=(const TWeak& fst, const TWeak& snd) noexcept {
        return fst.m_Ptr.owner_before(snd.m_Ptr) ||
            snd.m_Ptr.owner_before(fst.m_Ptr);
    }

    // Compare raw pointer
    friend bool operator!=(const TWeak& fst, const void* snd) noexcept {
        auto ptr = fst.m_Ptr.lock();
        return !ptr || ptr.get() != snd;
    }

    // Compare raw pointer
    friend bool operator!=(const void* fst, const TWeak& snd) noexcept {
        return snd != fst;
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator<(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() < snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator<=(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() <= snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator>(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() > snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator>=(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() >= snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator==(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() == snd.get();
    }

    template <typename TOtherType>
    requires sstl::is_managed_v<TOtherType>
    friend bool operator!=(const TWeak& fst, const TOtherType& snd) noexcept {
        return fst.get() != snd.get();
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive >> *inValue.get();
        }
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive << *inValue.get();
        }
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive >> *inValue.get();
        }
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive << *inValue.get();
        }
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive >> *inValue.get();
        }
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TWeak& inValue) {
        if (auto ptr = inValue.m_Ptr.lock()) {
            inArchive << *inValue.get();
        }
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

    std::weak_ptr<TType> m_Ptr;
};

template <typename TType>
struct TUnfurled<TWeak<TType>> {
    using Type = TType;
    constexpr static bool isManaged = true;
    constexpr static auto get = &TWeak<TType>::get;
};

#ifndef USING_CPPNS_IO_ARCHIVE
template<typename TType>
struct std::hash<TWeak<TType>> {
    size_t operator()(const TWeak<TType>& obj) const noexcept {
        if (auto ptr = obj.m_Ptr.lock()) {
            std::hash<std::shared_ptr<TType>> ptrHash;
            return ptrHash(ptr);
        }
        return 0;
    }
};
#endif

template <typename TType>
template <typename TOtherType>
constexpr_23 TShared<TType>::TShared(const TWeak<TOtherType>& inShared) noexcept
    : m_Ptr(inShared.m_ptr) {}