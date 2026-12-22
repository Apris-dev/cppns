#pragma once

#include <list>
#include "SequenceContainer.h"
#include "cppns/util/core/InitializerList.h"

template <typename TType>
struct TList : TSequenceContainer<TList<TType>> {

    using Super = TSequenceContainer<TList>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    TList() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    TList(TInitializerList<TType> inInit): mContainer(inInit) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TList(TArgs&&... inArgs) {
        (mContainer.emplace_back(std::forward<TArgs>(inArgs)), ...);
    }

    TList(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

    [[nodiscard]] size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return mContainer.empty();
    }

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
        return inIndex < getSize();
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
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        return *itr;
    }

    const TType& get(size_t inIndex) const {
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        return *itr;
    }

    void resize(size_t inAmt)
    requires std::is_default_constructible_v<TType> {
        mContainer.resize(inAmt);
    }

    void resize(const size_t inAmt, const std::function<TType(size_t)>& inFunc) {
        const size_t previousSize = getSize();
        for (size_t i = previousSize; i < inAmt; ++i) {
            mContainer.emplace_back(std::forward<TType>(inFunc(i)));
        }
    }

    TType& push()
    requires std::is_default_constructible_v<TType> {
        mContainer.emplace_back();
        return get(getSize() - 1);
    }

    size_t push(const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer.emplace_back(inObj);
        return getSize() - 1;
    }

    size_t push(TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer.emplace_back(std::move(inObj));
        return getSize() - 1;
    }

    void push(const size_t inIndex, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        mContainer.insert(itr, inObj);
    }

    void push(const size_t inIndex, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        mContainer.insert(itr, std::move(inObj));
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
        mContainer.erase(mContainer.begin());
    }

    void popAt(const size_t inIndex) {
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        mContainer.erase(itr);
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    void erase(const TOtherType& inObj) {
        ERASE(mContainer, inObj);
    }

    void sort()
    requires sutil::is_less_than_comparable_v<TType> {
        mContainer.sort();
    }

    template <typename TFunc>
    void sort(TFunc&& inFunc) {
        mContainer.sort(std::forward<TFunc>(inFunc));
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

    // List transfer can use splicing
    void transfer(TSequenceContainer<TList>& inList, const size_t inIndex) {
        auto itr = mContainer.begin();
        std::advance(itr, inIndex);
        SContainer::derived(inList).mContainer.splice(SContainer::derived(inList).mContainer.begin(), mContainer, itr);
    }

    template <typename TOtherContainerType>
    void append(const TSequenceContainer<TOtherContainerType>& inOtr) {
#ifdef __cpp_lib_containers_ranges
        mContainer.append_range(SContainer::getSubcontainer(inOtr));
#else
        mContainer.insert(mContainer.end(), SContainer::getSubcontainer(inOtr).begin(), SContainer::getSubcontainer(inOtr).end());
#endif
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return mContainer; }
    const auto& getSubcontainer() const { return mContainer; }

    TSubcontainerType<> mContainer;
};

template <typename TType>
struct TContainerTraits<TList<TType>> {
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::list<TOtherType>;
    using Iterator = typename SubcontainerType<>::iterator;
    using ReverseIterator = typename SubcontainerType<>::reverse_iterator;
    using ConstIterator = typename SubcontainerType<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerType<>::const_reverse_iterator;
    constexpr static auto ContainerType = EContainerType::SEQUENCE;
    constexpr static bool bIsContiguousMemory = false;
    constexpr static bool bIsLimitedAccess = false;
    constexpr static bool bIsForwardOnly = false;
    constexpr static bool bIsLimitedSize = false;
};

template <typename TType, typename... TArgs>
TList(TType, TArgs...) -> TList<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;
