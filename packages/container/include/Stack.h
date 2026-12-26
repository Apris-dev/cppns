#pragma once

#include "Deque.h"

// std::stack is already a wrapper around a deque, so we do that here too, and skip std::stack's own abstraction
template <typename TType>
struct TStack : TSequenceContainer<TStack<TType>> {

    using Super = TSequenceContainer<TStack>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    TStack() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    TStack(TInitializerList<TType> inInit): mContainer(inInit) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TStack(TArgs&&... inArgs) {
        (mContainer.emplace_back(std::forward<TArgs>(inArgs)), ...);
    }
    
    TStack(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

    [[nodiscard]] size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return mContainer.empty();
    }

    [[nodiscard]] TType& top() {
        return mContainer.back();
    }

    [[nodiscard]] const TType& top() const {
        return mContainer.back();
    }

    [[nodiscard]] typename Super::ConstIterator begin() const noexcept { return mContainer.begin(); }

    [[nodiscard]] typename Super::ConstIterator end() const noexcept { return mContainer.end(); }

    [[nodiscard]] bool isValid(const size_t inIndex) const {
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
        return top();
    }

    size_t push(const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer.emplace_back(inObj);
        return 0;
    }

    size_t push(TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer.emplace_back(std::move(inObj));
        return 0;
    }

    void clear() {
        mContainer.clear();
    }

    void pop() {
        mContainer.pop_back();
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
struct TContainerTraits<TStack<TType>> {
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::deque<TOtherType>;
    using Iterator = typename SubcontainerType<>::iterator;
    using ReverseIterator = typename SubcontainerType<>::reverse_iterator;
    using ConstIterator = typename SubcontainerType<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerType<>::const_reverse_iterator;
    constexpr static auto ContainerType = EContainerType::SEQUENCE;
    constexpr static bool bIsContiguousMemory = false;
    constexpr static bool bIsLimitedAccess = true;
    constexpr static bool bIsForwardOnly = true;
    constexpr static bool bIsLimitedSize = false;
};

template <typename TType, typename... TArgs>
TStack(TType, TArgs...) -> TStack<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;
