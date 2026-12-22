#pragma once

#include "Container.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TContainerType, typename TItrType>
requires (TContainerTraits<TContainerType>::ContainerType == EContainerType::SEQUENCE)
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

// A basic container of any amount of objects
// A size of 0 implies a dynamic array
template <typename TContainerType>
struct TSequenceContainer : SContainer {

    using Traits = TContainerTraits<TContainerType>;

    using TType = typename Traits::Type;

    template <typename TOtherType = TType>
    using TSubcontainerType = typename Traits::template SubcontainerType<TOtherType>;

    using Iterator = TVirtualIterator<TContainerType, typename Traits::Iterator>;
    using ReverseIterator = TVirtualIterator<TContainerType, typename Traits::ReverseIterator>;
    using ConstIterator = TVirtualIterator<TContainerType, typename Traits::ConstIterator>;
    using ConstReverseIterator = TVirtualIterator<TContainerType, typename Traits::ConstReverseIterator>;
    constexpr static bool bIsContiguousMemory = Traits::bIsContiguousMemory;
    constexpr static bool bIsLimitedAccess = Traits::bIsLimitedAccess;
    constexpr static bool bIsForwardOnly = Traits::bIsForwardOnly;
    constexpr static bool bIsLimitedSize = Traits::bIsLimitedSize;

    // Returns the size of the container
    [[nodiscard]] size_t getSize() const { return derived(*this).getSize(); }

    // Returns if the container is empty
    [[nodiscard]] bool isEmpty() const { return derived(*this).isEmpty(); }

    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] TType& top() { return derived(*this).top(); }

    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] const TType& top() const { return derived(*this).top(); }

    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] TType& bottom()
    requires (!bIsLimitedAccess) {
        return derived(*this).bottom();
    }
    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] const TType& bottom() const
    requires (!bIsLimitedAccess) {
        return derived(*this).bottom();
    }

    [[nodiscard]] Iterator begin() noexcept
    requires (!bIsLimitedAccess) {
        return derived(*this).begin();
    }

    // Allow const access for limited access (like asking people in a queue a question)
    [[nodiscard]] ConstIterator begin() const noexcept {
        return derived(*this).begin();
    }

    [[nodiscard]] ReverseIterator rbegin() noexcept
    requires (!bIsLimitedAccess && !bIsForwardOnly) {
        return derived(*this).rbegin();
    }

    [[nodiscard]] ConstReverseIterator rbegin() const noexcept
    requires (!bIsLimitedAccess && !bIsForwardOnly) {
        return derived(*this).rbegin();
    }

    [[nodiscard]] Iterator end() noexcept
    requires (!bIsLimitedAccess) {
        return derived(*this).end();
    }

    // Allow const access for limited access (like asking people in a queue a question)
    [[nodiscard]] ConstIterator end() const noexcept {
        return derived(*this).end();
    }

    [[nodiscard]] ReverseIterator rend() noexcept
    requires (!bIsLimitedAccess && !bIsForwardOnly) {
        return derived(*this).rend();
    }

    [[nodiscard]] ConstReverseIterator rend() const noexcept
    requires (!bIsLimitedAccess && !bIsForwardOnly) {
        return derived(*this).rend();
    }

    // Checks if a certain index is contained within the container
    [[nodiscard]] bool isValid(const size_t inIndex) const  { return derived(*this).isValid(inIndex); }

    // Checks if a certain object is contained within the container
    template <typename TOtherType>
    [[nodiscard]] bool contains(const TOtherType& inObj) const { return derived(*this).contains(inObj); }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return derived(*this).contains(inFunction);
    }

    template <typename... TOtherType>
    requires std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>
    [[nodiscard]] bool containsAll(const TOtherType&... inObj) {
        return derived(*this).containsAll(inObj...);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] bool containsAll(const TFunc&... inFunctions) {
        return derived(*this).containsAll(inFunctions...);
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] bool containsOne(const TOtherType&... inObj) {
        return derived(*this).containsOne(inObj...);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] bool containsOne(const TFunc&... inFunctions) {
        return derived(*this).containsOne(inFunctions...);
    }

    // Find a certain element in the container
    template <typename TOtherType>
    [[nodiscard]] size_t find(const TOtherType& inObj) const { return derived(*this).find(inObj); }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] size_t findFirst(const TFunc&... inFunctions) {
        return derived(*this).findFirst(inFunctions...);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] size_t findLast(const TFunc&... inFunctions) {
        return derived(*this).findLast(inFunctions...);
    }

    // Get an element at a specified index
    [[nodiscard]] TType& get(size_t inIndex)
    requires (!bIsLimitedAccess) {
        return derived(*this).get(inIndex);
    }
    // Get an element at a specified index
    [[nodiscard]] const TType& get(size_t inIndex) const
    requires (!bIsLimitedAccess) {
        return derived(*this).get(inIndex);
    }

    [[nodiscard]] TType& operator[](const size_t inIndex)
    requires (!bIsLimitedAccess) {
        return get(inIndex);
    }
    [[nodiscard]] const TType& operator[](const size_t inIndex) const
    requires (!bIsLimitedAccess) {
        return get(inIndex);
    }

    // Fills with default constructed objects
    void fill()
    requires (bIsLimitedSize)  { derived(*this).fill(); }

    // Fills with specified objects
    void fill(const TType& inObj)
    requires (bIsLimitedSize) { derived(*this).fill(inObj); }

    // Fills with objects returned by func
    void fill(const std::function<TType(size_t)>& inFunc)
    requires (bIsLimitedSize) { derived(*this).fill(inFunc); }

    // Fills container with n defaulted elements
    void resize(size_t inAmt)
    requires (!bIsLimitedSize) { derived(*this).resize(inAmt); }

    // Fills container with TType& elements with size amt
    void resize(size_t inAmt, const std::function<TType(size_t)>& inFunc)
    requires (!bIsLimitedSize) { derived(*this).resize(inAmt, inFunc); }

    // Reserves memory for n elements
    void reserve(size_t inAmt)
    requires bIsContiguousMemory {
        derived(*this).reserve(inAmt);
    }

    // Adds a defaulted element to the container
    TType& push() requires (!bIsLimitedSize) { return derived(*this).push(); }
    // Adds an element to the container, returning the index where it was added
    size_t push(const TType& inObj) requires (!bIsLimitedSize) { return derived(*this).push(inObj); }
    // Adds an element to the container, returning the index where it was added
    size_t push(TType&& inObj) requires (!bIsLimitedSize) { return derived(*this).push(std::move(inObj)); }
    // Inserts an element at a specified index
    void push(size_t inIndex, const TType& inObj)
    requires (!bIsLimitedAccess) {
        derived(*this).push(inIndex, inObj);
    }
    // Inserts an element at a specified index
    void push(size_t inIndex, TType&& inObj)
    requires (!bIsLimitedAccess) {
        derived(*this).push(inIndex, std::move(inObj));
    }

    // Replaces an element at a specified index, and returns the original
    void replace(size_t inIndex, const TType& inObj)
    requires (!bIsLimitedAccess) {
        derived(*this).push(inIndex, inObj);
    }
    // Replaces an element at a specified index, and returns the original
    void replace(size_t inIndex, TType&& inObj)
    requires (!bIsLimitedAccess) {
        derived(*this).replace(inIndex, std::move(inObj));
    }

    // Removes all elements from the container
    void clear() { derived(*this).clear(); }

    // Removes the topmost element from the container
    void pop() requires (!bIsLimitedSize) { derived(*this).pop(); }
    // Removes an element at the specified index
    void popAt(size_t inIndex)
    requires (!bIsLimitedAccess && !bIsLimitedSize) {
        derived(*this).popAt(inIndex);
    }
    // Removes a certain object from the container
    template <typename TOtherType>
    requires (!bIsLimitedAccess && !bIsLimitedSize)
    void erase(const TOtherType& inObj) {
        derived(*this).erase(inObj);
    }

    void sort()
    requires (!bIsLimitedAccess && !bIsForwardOnly) {
        derived(*this).sort();
    }

    template <typename TFunc>
    requires (!bIsLimitedAccess && !bIsForwardOnly)
    void sort(TFunc&& inFunc) {
        derived(*this).sort(std::forward<TFunc>(inFunc));
    }

    // Moves an object at index from this to container otr
    template <typename TOtherContainerType>
    requires (!bIsLimitedAccess && !bIsLimitedSize)
    void transfer(TSequenceContainer<TOtherContainerType>& inOtr, const size_t inIndex) {
        derived(*this).transfer(inOtr, inIndex);
    }

    // Appends another container to this current one
    template <typename TOtherContainerType>
    requires (!bIsLimitedSize)
    void append(const TSequenceContainer<TOtherContainerType>& inOtr) {
        derived(*this).append(inOtr);
    }

    void doFor(const size_t inIndex, const std::function<void(TType&)>& inFunc) {
        inFunc(get(inIndex));
    }

    void doFor(const size_t inIndex, const std::function<void(const TType&)>& inFunc) const {
        inFunc(get(inIndex));
    }

    void doFor(const size_t inStart, const size_t inEnd, const std::function<void(size_t, TType&)>& inFunc) {
        for (size_t i = inStart; i < inEnd; ++i) {
            inFunc(i, get(i));
        }
    }

    void doFor(const size_t inStart, const size_t inEnd, const std::function<void(size_t, const TType&)>& inFunc) const {
        for (size_t i = inStart; i < inEnd; ++i) {
            inFunc(i, get(i));
        }
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TSequenceContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&](size_t) {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TSequenceContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TSequenceContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&](size_t) {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TSequenceContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TSequenceContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&](size_t) {
            TType obj;
            inArchive >> obj;
            return obj;
        });
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TSequenceContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

};