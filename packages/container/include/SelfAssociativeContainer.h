#pragma once

#include "Container.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TContainerType, typename TItrType>
requires (TContainerTraits<TContainerType>::ContainerType == EContainerType::SELF_ASSOCIATIVE)
struct TVirtualIterator<TContainerType, TItrType> {
    using Traits = TContainerTraits<TContainerType>;

    constexpr_20 TVirtualIterator(const TItrType& inItr): mItr(inItr) {}

    constexpr_23 decltype(auto) operator*() noexcept { //returns ref
        return *mItr;
    }

    constexpr_20 decltype(auto) operator->() noexcept { //returns pointer
        return mItr.operator->();
    }

    constexpr_20 decltype(auto) operator[](const int inOffset) noexcept {
        return mItr[inOffset];
    }

    constexpr_20 decltype(auto) operator[](const int inOffset) const noexcept {
        return mItr[inOffset];
    }

    constexpr_20 bool operator==(TVirtualIterator inOtr) {
        return mItr == inOtr.mItr;
    }

    constexpr_20 bool operator!=(TVirtualIterator inOtr) {
        return mItr != inOtr.mItr;
    }

    constexpr_20 bool operator<(const TVirtualIterator& inOtr) const noexcept {
        return mItr < inOtr.mItr;
    }

    constexpr_20 bool operator>(const TVirtualIterator& inOtr) const noexcept {
        return inOtr < *this;
    }

    constexpr_20 bool operator<=(const TVirtualIterator& inOtr) const noexcept {
        return !(inOtr < *this);
    }

    constexpr_20 bool operator>=(const TVirtualIterator& inOtr) const noexcept {
        return !(*this < inOtr);
    }

    constexpr TVirtualIterator& operator++() noexcept {
        std::advance(mItr, 1);
        return *this;
    }

    constexpr TVirtualIterator operator++(int) noexcept {
        TVirtualIterator otr = *this;
        ++*this;
        return otr;
    }

    constexpr TVirtualIterator& operator+=(const int inOffset) noexcept {
        std::advance(mItr, inOffset);
        return *this;
    }

    constexpr TVirtualIterator operator+(const int inOffset) noexcept {
        TVirtualIterator otr = *this;
        otr += inOffset;
        return otr;
    }

    constexpr friend TVirtualIterator operator+(const int inOffset, TVirtualIterator inOtr) noexcept {
        inOtr += inOffset;
        return inOtr;
    }

    constexpr TVirtualIterator& operator--() noexcept {
        std::advance(mItr, -1);
        return *this;
    }

    constexpr TVirtualIterator operator--(int) noexcept {
        TVirtualIterator otr = *this;
        --*this;
        return otr;
    }

    constexpr TVirtualIterator& operator-=(const int inOffset) noexcept {
        std::advance(mItr, -inOffset);
        return *this;
    }

    constexpr TVirtualIterator operator-(const int inOffset) noexcept {
        TVirtualIterator otr = *this;
        otr -= inOffset;
        return otr;
    }

    constexpr friend TVirtualIterator operator-(const int inOffset, TVirtualIterator inOtr) noexcept {
        inOtr -= inOffset;
        return inOtr;
    }

    TItrType mItr;
};

// Designed to be a container without indexing
// Note: always requires a comparable type
/*template <typename TContainerType,
    std::enable_if_t<sutil::is_equality_comparable_v<typename TContainerTraits<TContainerType>::Type, typename TContainerTraits<TContainerType>::Type>, int> = 0
>*/
template <typename TContainerType>
struct TSelfAssociativeContainer : SContainer {

    using Traits = TContainerTraits<TContainerType>;

    using TType = typename Traits::Type;

    template <typename TOtherType = TType>
    using TSubcontainerType = typename Traits::template SubcontainerType<TOtherType>;

    using Iterator = TVirtualIterator<TContainerType, typename Traits::Iterator>;
    using ReverseIterator = TVirtualIterator<TContainerType, typename Traits::ReverseIterator>;
    using ConstIterator = TVirtualIterator<TContainerType, typename Traits::ConstIterator>;
    using ConstReverseIterator = TVirtualIterator<TContainerType, typename Traits::ConstReverseIterator>;
    constexpr static bool bHasHashing = Traits::bHasHashing;
    constexpr static bool bIsForwardOnly = Traits::bIsForwardOnly;

    // Returns the size of the container
    [[nodiscard]] size_t getSize() const { return derived(*this).getSize(); }

    // Returns if the container is empty
    [[nodiscard]] bool isEmpty() const { return derived(*this).isEmpty(); }

    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] const TType& top() const { return derived(*this).top(); }

    // Gets the last element possible, or the 'bottom' of the container
    [[nodiscard]] const TType& bottom() const { return derived(*this).bottom(); }

    [[nodiscard]] Iterator begin() noexcept { return derived(*this).begin(); }

    [[nodiscard]] ConstIterator begin() const noexcept { return derived(*this).begin(); }

    [[nodiscard]] ReverseIterator rbegin() noexcept requires (!bIsForwardOnly) { return derived(*this).rbegin(); }

    [[nodiscard]] ConstReverseIterator rbegin() const noexcept requires (!bIsForwardOnly) { return derived(*this).rbegin(); }

    [[nodiscard]] Iterator end() noexcept { return derived(*this).end(); }

    [[nodiscard]] ConstIterator end() const noexcept { return derived(*this).end(); }

    [[nodiscard]] ReverseIterator rend() noexcept requires (!bIsForwardOnly) { return derived(*this).rend(); }

    [[nodiscard]] ConstReverseIterator rend() const noexcept requires (!bIsForwardOnly) { return derived(*this).rend(); }

    // Checks if a certain index is contained within the container
    [[nodiscard]] bool isValid(const size_t inIndex) const {
        return inIndex < getSize();
    }

    // Checks if a certain object is contained within the container
    template <typename TOtherType>
    [[nodiscard]] bool contains(const TOtherType& inObj) const { return derived(*this).contains(inObj); }

    // Fills container with n defaulted elements
    void resize(size_t inAmt) { derived(*this).resize(inAmt); }

    // Fills container with TType& elements with size amt
    void resize(size_t inAmt, const std::function<TType()>& inFunc) { derived(*this).resize(inAmt, inFunc); }

    // Reserves memory for n elements
    void reserve(size_t inAmt) requires bHasHashing{ derived(*this).reserve(inAmt); }

    // Adds a defaulted element to the container
    const TType& push() { return derived(*this).push(); }
    // Adds an element to the container
    void push(const TType& inObj) { derived(*this).push(inObj); }
    // Adds an element to the container
    void push(TType&& inObj) { derived(*this).push(std::move(inObj)); }

    // Replaces a specified element with another element
    void replace(const TType& inTgt, const TType& inObj) { derived(*this).replace(inTgt, inObj); }
    // Replaces a specified element with another element
    void replace(const TType& inTgt, TType&& inObj) { derived(*this).replace(inTgt, std::move(inObj)); }

    // Removes all elements from the container
    void clear() { derived(*this).clear(); }

    // Removes the topmost element from the container
    void pop() { derived(*this).pop(); }
    // Removes an element from the container
    template <typename TOtherType>
    void erase(const TOtherType& inObj) { derived(*this).erase(inObj); }

    // Moves an object from this to container otr
    template <typename TOtherContainerType, typename TOtherType>
    void transfer(TSelfAssociativeContainer<TOtherContainerType>& inOtr, TOtherType& inObj) {
        derived(*this).transfer(inOtr, inObj);
    }

    // Appends another container to this current one
    template <typename TOtherContainerType>
    void append(const TSelfAssociativeContainer<TOtherContainerType>& inOtr) {
        derived(*this).append(inOtr);
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TSelfAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TSelfAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TSelfAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TSelfAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TSelfAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TSelfAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

};