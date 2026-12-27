#pragma once

#include "Container.h"
#include "cppns/util/core/Pair.h"

#include "cppns/io/core/BinaryArchive.h"
#include "cppns/io/core/StringArchive.h"
#include "cppns/io/core/TextArchive.h"

template <typename TContainerType, typename TItrType>
requires (TContainerTraits<TContainerType>::ContainerType == EContainerType::ASSOCIATIVE)
struct TVirtualIterator<TContainerType, TItrType> {

    using Traits = TContainerTraits<TContainerType>;

    constexpr_20 TVirtualIterator(const TItrType& inItr): mItr(inItr) {}
    
    constexpr_23 decltype(auto) operator*() noexcept { //returns ref
        using KeyType = typename Traits::KeyType;
        using ValueType = typename Traits::ValueType;
        constexpr static bool isConst = std::is_const_v<std::remove_reference_t<decltype(*mItr)>>;
        return reinterpret_cast<std::conditional_t<isConst, const TPair<KeyType, ValueType>&, TPair<KeyType, ValueType>&>>(*mItr);
    }

    constexpr_20 decltype(auto) operator->() noexcept { //returns pointer
        using KeyType = typename Traits::KeyType;
        using ValueType = typename Traits::ValueType;
        return reinterpret_cast<TPair<KeyType, ValueType>*>(mItr.operator->());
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

// Designed to be a container with a key for indexing
// Note: always requires a comparable key type
/*template <typename TContainerType,
    std::enable_if_t<sutil::is_equality_comparable_v<typename TContainerTraits<TContainerType>::KeyType, typename TContainerTraits<TContainerType>::KeyType>, int> = 0
>*/
template <typename TContainerType>
struct TAssociativeContainer : SContainer {

    using Traits = TContainerTraits<TContainerType>;

    using TKeyType = typename Traits::KeyType;
    using TValueType = typename Traits::ValueType;

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    using TSubcontainerType = typename Traits::template SubcontainerType<TOtherKeyType, TOtherValueType>;

    using Iterator = TVirtualIterator<TContainerType, typename Traits::Iterator>;
    using ReverseIterator = TVirtualIterator<TContainerType, typename Traits::ReverseIterator>;
    using ConstIterator = TVirtualIterator<TContainerType, typename Traits::ConstIterator>;
    using ConstReverseIterator = TVirtualIterator<TContainerType, typename Traits::ConstReverseIterator>;
    constexpr static bool bHasHashing = Traits::bHasHashing;

    // Returns the size of the container
    [[nodiscard]] size_t getSize() const { return derived(*this).getSize(); }

    // Returns if the container is empty
    [[nodiscard]] bool isEmpty() const { return derived(*this).isEmpty(); }

    // Gets the first element possible, or the 'top' of the container
    [[nodiscard]] TPair<TKeyType, const TValueType&> top() const { return derived(*this).top(); }

    // Gets the last element possible, or the 'bottom' of the container
    [[nodiscard]] TPair<TKeyType, const TValueType&> bottom() const { return derived(*this).bottom(); }

    [[nodiscard]] Iterator begin() noexcept { return derived(*this).begin(); }

    [[nodiscard]] ConstIterator begin() const noexcept { return derived(*this).begin(); }

    [[nodiscard]] ReverseIterator rbegin() noexcept { return derived(*this).rbegin(); }

    [[nodiscard]] ConstReverseIterator rbegin() const noexcept { return derived(*this).rbegin(); }

    [[nodiscard]] Iterator end() noexcept { return derived(*this).end(); }

    [[nodiscard]] ConstIterator end() const noexcept { return derived(*this).end(); }

    [[nodiscard]] ReverseIterator rend() noexcept { return derived(*this).rend(); }

    [[nodiscard]] ConstReverseIterator rend() const noexcept { return derived(*this).rend(); }

    // Checks if a certain key is contained within the container
    [[nodiscard]] bool isValid(const TKeyType& inKey) const { return derived(*this).isValid(inKey); }

    // Checks if a certain object is contained within the container
    template <typename TOtherValueType>
    [[nodiscard]] bool contains(const TOtherValueType& inObj) const { return derived(*this).contains(inObj); }

    // Find a certain element in the container
    template <typename TOtherValueType>
    [[nodiscard]] TKeyType find(const TOtherValueType& inObj) const { return derived(*this).find(inObj); }

    // Get an element at a specified key
    [[nodiscard]] TValueType& get(const TKeyType& inKey) { return derived(*this).get(inKey); }
    // Get an element at a specified key
    [[nodiscard]] const TValueType& get(const TKeyType& inKey) const { return derived(*this).get(inKey); }

    // Fills container with TType& elements with size amt
    void resize(size_t inAmt, const std::function<TPair<TKeyType, TValueType>()>& inFunc) { derived(*this).resize(inAmt, inFunc); }

    // Reserves memory for n elements
    void reserve(size_t inAmt) requires bHasHashing { derived(*this).reserve(inAmt); }

    // Adds a defaulted element to the container
    TPair<TKeyType, const TValueType&> push() { return derived(*this).push(); }
    // Adds a defaulted element at key to the container
    TValueType& push(const TKeyType& inKey) { return derived(*this).push(inKey); }
    // Adds an element value at key to the container
    TValueType& push(const TKeyType& inKey, const TValueType& inValue) { return derived(*this).push(inKey, inValue); }
    // Adds an element value at key to the container
    TValueType& push(const TKeyType& inKey, TValueType&& inValue) { return derived(*this).push(inKey, std::move(inValue)); }
    // Adds an element to the container
    void push(const TPair<TKeyType, TValueType>& inPair) { derived(*this).push(inPair); }
    // Adds an element to the container
    void push(TPair<TKeyType, TValueType>&& inPair) { derived(*this).push(std::move(inPair)); }
    // Replaces a specified element at key with another element
    void replace(const TKeyType& inKey, const TValueType& inObj) { derived(*this).replace(inKey, inObj); }
    // Replaces a specified element at key with another element
    void replace(const TKeyType& inKey, TValueType&& inObj) { derived(*this).replace(inKey, std::move(inObj)); }

    // Removes all elements from the container
    void clear() { derived(*this).clear(); }

    // Removes the topmost element from the container
    void pop() { derived(*this).pop(); }
    // Removes an element at key from the container
    void pop(const TKeyType& inKey) { derived(*this).pop(inKey); }

    // Moves an object at key from this to container otr
    template <typename TOtherContainerType>
    void transfer(TAssociativeContainer<TOtherContainerType>& inOtr, const TKeyType& inKey) {
        derived(*this).transfer(inOtr, inKey);
    }

    // Appends another container to this current one
    template <typename TOtherContainerType>
    void append(const TAssociativeContainer<TOtherContainerType>& inOtr) {
        derived(*this).append(inOtr);
    }

    friend CBinaryReader& operator>>(CBinaryReader& inArchive, TAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TPair<TKeyType, TValueType> pair;
            inArchive >> pair;
            return pair;
        });
        return inArchive;
    }

    friend CBinaryWriter& operator<<(CBinaryWriter& inArchive, const TAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CStringReader& operator>>(CStringReader& inArchive, TAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TPair<TKeyType, TValueType> pair;
            inArchive >> pair;
            return pair;
        });
        return inArchive;
    }

    friend CStringWriter& operator<<(CStringWriter& inArchive, const TAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

    friend CTextReader& operator>>(CTextReader& inArchive, TAssociativeContainer& inValue) {
        size_t size;
        inArchive >> size;
        inValue.resize(size, [&] {
            TPair<TKeyType, TValueType> pair;
            inArchive >> pair;
            return pair;
        });
        return inArchive;
    }

    friend CTextWriter& operator<<(CTextWriter& inArchive, const TAssociativeContainer& inValue) {
        inArchive << inValue.getSize();
        for (const auto& obj : inValue) {
            inArchive << obj;
        }
        return inArchive;
    }

};