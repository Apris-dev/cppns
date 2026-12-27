#pragma once

#include <algorithm>
#include "SequenceContainer.h"
#include "cppns/util/core/InitializerList.h"

/*
 * Max Heap does not have limited access like a queue or stack but rather always orders itself in a particular way
 * In this case, the heap guarantees the top element to always be the largest element but does NOT guarantee descending order
 */
template <typename TType>
struct TMaxHeap : TSequenceContainer<TMaxHeap<TType>> {

    using Super = TSequenceContainer<TMaxHeap>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    constexpr_20 TMaxHeap() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    constexpr_20 TMaxHeap(TInitializerList<TType> inInit): mContainer(inInit) {
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    constexpr_20 explicit TMaxHeap(TArgs&&... inArgs) {
        mContainer.reserve(sizeof...(TArgs));
        (mContainer.emplace_back(std::forward<TArgs>(inArgs)), ...);
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    constexpr_20 TMaxHeap(const TSubcontainerType<>& inOtr): mContainer(inOtr) {
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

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

    [[nodiscard]] bool isValid(size_t inIndex) const {
        return  inIndex < getSize();
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    bool contains(const TOtherType& inObj) const {
        return CONTAINS(mContainer, inObj);
    }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return CONTAINS_IF(mContainer, inFunction);
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] bool containsAll(const TOtherType&... inObj) {
        bool res = true;
        ((res &= CONTAINS(mContainer, inObj)), ...);
        return res;
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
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

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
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

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
    [[nodiscard]] size_t findFirst(const TFunc&... inFunctions) {
        auto func = [&](const auto& inObj) {
            bool res = false;
            ((res |= inFunctions(inObj)), ...);
            return res;
        };

        return find(func);
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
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

    void resize(size_t inAmt)
    requires std::is_default_constructible_v<TType> {
        mContainer.resize(inAmt);
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    void resize(size_t inAmt, const std::function<TType(size_t)>& inFunc) {
        const size_t previousSize = getSize();
        mContainer.reserve(inAmt);
        for (size_t i = previousSize; i < inAmt; ++i) {
            mContainer.emplace_back(std::forward<TType>(inFunc(i)));
        }
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    void reserve(size_t inAmt) {
        mContainer.reserve(inAmt);
    }

    TType& push()
    requires std::is_default_constructible_v<TType> {
        mContainer.emplace_back();
        std::push_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
        return get(getSize() - 1);
    }

    size_t push(const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer.emplace_back(inObj);
        std::push_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
        return getSize() - 1;
    }

    size_t push(TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer.emplace_back(std::move(inObj));
        std::push_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
        return getSize() - 1;
    }

    void push(const size_t inIndex, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer.insert(mContainer.begin() + inIndex, inObj);
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    void push(const size_t inIndex, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer.insert(mContainer.begin() + inIndex, std::move(inObj));
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    void replace(const size_t inIndex, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        popAt(inIndex);
        push(inIndex, inObj);
    }

    void replace(const size_t inIndex, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        popAt(inIndex);
        push(inIndex, std::move(inObj));
    }

    void clear() {
        mContainer.clear();
    }

    void pop() {
        std::pop_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
        popAt(0);
    }

    void popAt(const size_t inIndex) {
        mContainer.erase(mContainer.begin() + inIndex);
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    void erase(const TOtherType& inObj) {
        ERASE(mContainer, inObj);
    }

    template <typename TOtherContainerType>
    void transfer(TSequenceContainer<TOtherContainerType>& inOtr, const size_t inIndex) {
        // Prefer move, but copy if not available
        auto& obj = get(inIndex);
        if constexpr (std::is_move_constructible_v<TType>) {
            inOtr.push(std::move(obj));
        } else {
            inOtr.push(obj);
        }
        popAt(inIndex);
    }

    template <typename TOtherContainerType>
    void append(const TSequenceContainer<TOtherContainerType>& inOtr) {
#ifdef __cpp_lib_containers_ranges
        mContainer.append_range(SContainer::getSubcontainer(inOtr));
#else
        mContainer.insert(mContainer.end(), SContainer::getSubcontainer(inOtr).begin(), SContainer::getSubcontainer(inOtr).end());
#endif
        std::make_heap(mContainer.begin(), mContainer.end(), std::less<TType>{});
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return mContainer; }
    const auto& getSubcontainer() const { return mContainer; }

    TSubcontainerType<> mContainer;
    
};

template <typename TType>
struct TContainerTraits<TMaxHeap<TType>> {
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::vector<TOtherType>;
    using Iterator = typename SubcontainerType<>::iterator;
    using ReverseIterator = typename SubcontainerType<>::reverse_iterator;
    using ConstIterator = typename SubcontainerType<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerType<>::const_reverse_iterator;
    constexpr static auto ContainerType = EContainerType::SEQUENCE;
    constexpr static bool bIsContiguousMemory = true;
    constexpr static bool bIsLimitedAccess = false;
    constexpr static bool bIsForwardOnly = true;
    constexpr static bool bIsLimitedSize = false;
};

template <typename TType, typename... TArgs>
TMaxHeap(TType, TArgs...) -> TMaxHeap<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;
