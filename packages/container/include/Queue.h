#pragma once

#include "Deque.h"

// std::queue is already a wrapper around a deque, so we do that here too, and skip std::queue's own abstraction
template <typename TType>
struct TQueue : TSequenceContainer<TQueue<TType>> {

    using Super = TSequenceContainer<TQueue>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    TQueue() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    TQueue(TInitializerList<TType> init): m_Container(init) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TQueue(TArgs&&... args) {
        (m_Container.emplace_back(std::forward<TArgs>(args)), ...);
    }
    
    TQueue(const TSubcontainerType<>& otr): m_Container(otr) {}

    [[nodiscard]] size_t getSize() const {
        return m_Container.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return m_Container.empty();
    }

    [[nodiscard]] TType& top() {
        return m_Container.front();
    }

    [[nodiscard]] const TType& top() const {
        return m_Container.front();
    }

    [[nodiscard]] typename Super::ConstIterator begin() const noexcept { return m_Container.begin(); }

    [[nodiscard]] typename Super::ConstIterator end() const noexcept { return m_Container.end(); }

    [[nodiscard]] bool isValid(size_t index) const {
        return index < getSize();
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    bool contains(const TOtherType& obj) const {
        return CONTAINS(m_Container, obj);
    }

    [[nodiscard]] bool contains(const std::function<bool(const TType&)>& inFunction) {
        return CONTAINS_IF(m_Container, inFunction);
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] bool containsAll(const TOtherType&... obj) {
        bool res = true;
        ((res &= CONTAINS(m_Container, obj)), ...);
        return res;
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
    [[nodiscard]] bool containsAll(const TFunc&... inFunctions) {
        bool res = true;
        ((res &= CONTAINS_IF(m_Container, inFunctions)), ...);
        return res;
    }

    template <typename... TOtherType,
        std::enable_if_t<std::conjunction_v<sutil::is_equality_comparable<TType, TOtherType>...>, int> = 0
    >
    [[nodiscard]] bool containsOne(const TOtherType&... obj) {
        bool res = false;
        ((res |= CONTAINS(m_Container, obj)), ...);
        return res;
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
    [[nodiscard]] bool containsOne(const TFunc&... inFunctions) {
        bool res = false;
        ((res |= CONTAINS_IF(m_Container, inFunctions)), ...);
        return res;
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    size_t find(const TOtherType& obj) const {
        return DISTANCE(m_Container, obj);
    }

    size_t find(const std::function<bool(const TType&)>& inFunction) {
        return DISTANCE_IF(m_Container, inFunction);
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
    [[nodiscard]] size_t findFirst(const TFunc&... inFunctions) {
        auto func = [&](const auto& obb) {
            bool res = false;
            ((res |= inFunctions(obb)), ...);
            return res;
        };

        return find(func);
    }

    template <typename... TFunc,
        std::enable_if_t<std::conjunction_v<std::is_invocable_r<bool, TFunc, const TType&>...>, int> = 0
    >
    [[nodiscard]] size_t findLast(const TFunc&... inFunctions) {
        auto func = [&](const auto& obb) {
            bool res = false;
            ((res |= inFunctions(obb)), ...);
            return res;
        };

        return DISTANCE_LAST_IF(m_Container, func);
    }

    void resize(size_t amt)
    requires std::is_default_constructible_v<TType> {
        m_Container.resize(amt);
    }

    void resize(const size_t amt, const std::function<TType(size_t)>& func) {
        const size_t previousSize = getSize();
        for (size_t i = previousSize; i < amt; ++i) {
            m_Container.emplace_back(std::forward<TType>(func(i)));
        }
    }

    TType& push()
    requires std::is_default_constructible_v<TType> {
        m_Container.emplace_back();
        return top();
    }

    size_t push(const TType& obj)
    requires std::is_copy_constructible_v<TType> {
        m_Container.emplace_back(obj);
        return getSize() - 1;
    }

    size_t push(TType&& obj)
    requires std::is_move_constructible_v<TType> {
        m_Container.emplace_back(std::move(obj));
        return getSize() - 1;
    }

    void clear() {
        m_Container.clear();
    }

    void pop() {
        m_Container.pop_front();
    }

    template <typename TOtherContainerType>
    void append(const TSequenceContainer<TOtherContainerType>& otr) {
#ifdef __cpp_lib_containers_ranges
        m_Container.append_range(SContainer::getSubcontainer(otr));
#else
        m_Container.insert(m_Container.end(), SContainer::getSubcontainer(otr).begin(), SContainer::getSubcontainer(otr).end());
#endif
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return m_Container; }
    const auto& getSubcontainer() const { return m_Container; }

    TSubcontainerType<> m_Container;
};

template <typename TType>
struct TContainerTraits<TQueue<TType>> {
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
TQueue(TType, TArgs...) -> TQueue<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;
