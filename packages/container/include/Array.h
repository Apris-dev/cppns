#pragma once

#include <array>
#include "SequenceContainer.h"
#include "cppns/util/core/InitializerList.h"

template <typename TType, size_t TSize>
struct TArray : TSequenceContainer<TArray<TType, TSize>> {

    using Super = TSequenceContainer<TArray>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    constexpr_20 TArray() = default;

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    constexpr_20 TArray(TArgs&&... inArgs) {
        if (sizeof...(TArgs) > TSize) {
            throw std::runtime_error("Varargs contains too many elements for TArray!");
        }

        size_t index = 0;
        (arrayArgsInit(std::forward<TArgs>(inArgs), index), ...);
    }

    constexpr_20 TArray(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

    [[nodiscard]] size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return mContainer.empty();
    }

    [[nodiscard]] TType* data() { return mContainer.data(); }

    [[nodiscard]] const TType* data() const { return mContainer.data(); }

    [[nodiscard]] TType& top() {
        return mContainer.front();
    }

    [[nodiscard]] const TType& top() const {
        return mContainer.front();
    }

    [[nodiscard]] TType& bottom() {
        return mContainer.back();
    }

    [[nodiscard]] const TType& bottom() const {
        return mContainer.back();
    }

    [[nodiscard]] typename Super::Iterator begin() noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] typename Super::ConstIterator begin() const noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] typename Super::ReverseIterator rbegin() noexcept {
        return mContainer.rbegin();
    }

    [[nodiscard]] typename Super::ConstReverseIterator rbegin() const noexcept {
        return mContainer.rbegin();
    }

    [[nodiscard]] typename Super::Iterator end() noexcept {
        return mContainer.end();
    }

    [[nodiscard]] typename Super::ConstIterator end() const noexcept {
        return mContainer.end();
    }

    [[nodiscard]] typename Super::ReverseIterator rend() noexcept {
        return mContainer.rend();
    }

    [[nodiscard]] typename Super::ConstReverseIterator rend() const noexcept {
        return mContainer.rend();
    }

    [[nodiscard]] bool isValid(const size_t inIndex) const {
        return inIndex < TSize;
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    bool contains(const TOtherType& inObj) const {
        return CONTAINS(mContainer, inObj);
    }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return CONTAINS_IF(mContainer, inFunction);
    }

    template <typename... TOtherType>
    requires std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>
    [[nodiscard]] bool containsAll(const TOtherType&... inObj) {
        bool res = true;
        ((res &= CONTAINS(mContainer, inObj)), ...);
        return res;
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] bool containsAll(const TFunc&... inFunctions) {
        bool res = true;
        ((res &= CONTAINS_IF(mContainer, inFunctions)), ...);
        return res;
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] bool containsOne(const TOtherType&... inObj) {
        bool res = false;
        ((res |= CONTAINS(mContainer, inObj)), ...);
        return res;
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] bool containsOne(const TFunc&... inFunctions) {
        bool res = false;
        ((res |= CONTAINS_IF(mContainer, inFunctions)), ...);
        return res;
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    size_t find(const TOtherType& inObj) const {
        return DISTANCE(mContainer, inObj);
    }

    size_t find(const std::function<bool(const TType&)>& inFunction) {
        return DISTANCE_IF(mContainer, inFunction);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] size_t findFirst(const TFunc&... inFunctions) {
        auto func = [&](const auto& inObj) {
            bool res = false;
            ((res |= inFunctions(inObj)), ...);
            return res;
        };

        return find(func);
    }

    template <typename... TFunc>
    requires std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>
    [[nodiscard]] size_t findLast(const TFunc&... inFunctions) {
        auto func = [&](const auto& inObj) {
            bool res = false;
            ((res |= inFunctions(inObj)), ...);
            return res;
        };

        return DISTANCE_LAST_IF(mContainer, func);
    }

    TType& get(size_t inIndex) {
        return mContainer[inIndex];
    }

    const TType& get(size_t inIndex) const {
        return mContainer[inIndex];
    }

    void fill()
    requires std::is_default_constructible_v<TType> {
        mContainer.fill(TType{});
    }

    void fill(const TType& inObj) {
        mContainer.fill(inObj);
    }

    void fill(const std::function<TType(size_t)>& inFunc) {
        for (size_t i = 0; i < TSize; ++i) {
            replace(i, std::forward<TType>(inFunc(i)));
        }
    }

    void push(const size_t inIndex, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        replace(inIndex, inObj);
    }

    void push(const size_t inIndex, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        replace(inIndex, std::move(inObj));
    }

    void replace(const size_t inIndex, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer[inIndex] = inObj;
    }

    void replace(const size_t inIndex, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer[inIndex] = std::move(inObj);
    }

    // Array is on stack, it is destroyed when out of scope
    // Instead, fill with dummy variables
    void clear()
    requires std::is_default_constructible_v<TType> {
        fill();
    }

    void sort()
    requires sutil::is_less_than_comparable_v<TType> {
        SORT(mContainer);
    }

    template <typename TFunc>
    void sort(TFunc&& inFunc) {
        SORT_F(mContainer, std::forward<TFunc>(inFunc));
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return mContainer; }
    const auto& getSubcontainer() const { return mContainer; }

    void arrayArgsInit(const TType& inObj, size_t& inIndex) noexcept {
        mContainer[inIndex] = inObj;
        inIndex++;
    }

    void arrayArgsInit(TType&& inObj, size_t& inIndex) noexcept {
        mContainer[inIndex] = std::move(inObj);
        inIndex++;
    }

    TSubcontainerType<> mContainer;
};

template <typename TType, size_t TSize>
struct TContainerTraits<TArray<TType, TSize>> {
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::array<TOtherType, TSize>;
    using Iterator = typename SubcontainerType<>::iterator;
    using ReverseIterator = typename SubcontainerType<>::reverse_iterator;
    using ConstIterator = typename SubcontainerType<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerType<>::const_reverse_iterator;
    constexpr static auto ContainerType = EContainerType::SEQUENCE;
    constexpr static bool bIsContiguousMemory = true;
    constexpr static bool bIsLimitedAccess = false;
    constexpr static bool bIsForwardOnly = false;
    constexpr static bool bIsLimitedSize = true;
};

template <typename TType, typename... TArgs>
TArray(TType, TArgs...) -> TArray<typename sstl::EnforceConvertible<TType, TArgs...>::Type, sizeof...(TArgs) + 1>;