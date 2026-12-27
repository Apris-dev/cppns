#pragma once

#include <set>
#include "SelfAssociativeContainer.h"
#include "cppns/util/core/InitializerList.h"

template <typename TType>
requires sutil::is_less_than_comparable_v<TType>
struct TPriorityMultiSet : TSelfAssociativeContainer<TPriorityMultiSet<TType>> {

    using Super = TSelfAssociativeContainer<TPriorityMultiSet>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    TPriorityMultiSet() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    TPriorityMultiSet(TInitializerList<TType> inInit): mContainer(inInit) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TPriorityMultiSet(TArgs&&... inArgs) {
        (mContainer.emplace(std::forward<TArgs>(inArgs)), ...);
    }

    TPriorityMultiSet(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

    [[nodiscard]] size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return mContainer.empty();
    }

    [[nodiscard]] const TType& top() const {
        return *mContainer.begin();
    }

    [[nodiscard]] const TType& bottom() const {
        auto itr = mContainer.end();
        --itr;
        return *itr;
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

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    bool contains(const TOtherType& inObj) const {
        if constexpr (std::is_same_v<TType, TOtherType>) {
            return mContainer.contains(inObj);
        } else {
            return CONTAINS(mContainer, inObj);
        }
    }

    void resize(const size_t inAmt)
    requires std::is_default_constructible_v<TType> {
        for (size_t i = getSize(); i < inAmt; ++i) {
            mContainer.emplace();
        }
    }

    void resize(const size_t inAmt, const std::function<TType()>& inFunc) {
        for (size_t i = getSize(); i < inAmt; ++i) {
            mContainer.emplace(std::forward<TType>(inFunc()));
        }
    }

    const TType& push()
    requires std::is_default_constructible_v<TType> {
        mContainer.emplace();
        return top();
    }

    void push(const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        mContainer.emplace(inObj);
    }

    void push(TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        mContainer.emplace(std::move(inObj));
    }

    void replace(const TType& inTgt, const TType& inObj)
    requires std::is_copy_constructible_v<TType> {
        // Since this container is unordered, replacing doesn't need to set at the same index
        pop(inTgt);
        mContainer.insert(inObj);
    }

    void replace(const TType& inTgt, TType&& inObj)
    requires std::is_move_constructible_v<TType> {
        pop(inTgt);
        mContainer.insert(std::move(inObj));
    }

    void clear() {
        mContainer.clear();
    }

    void pop() {
        mContainer.erase(mContainer.begin());
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    void erase(const TOtherType& inObj) {
        if constexpr (std::is_same_v<TType, TOtherType>) {
            mContainer.erase(inObj);
        } else {
            ERASE(mContainer, inObj);
        }
    }

    // Moves an object from this to container otr
    template <typename TOtherContainerType, typename TOtherType>
    void transfer(TSelfAssociativeContainer<TOtherContainerType>& inOtr, TOtherType& inObj) {
        if (!this->contains(inObj)) return;
        typename decltype(mContainer)::node_type itr;
        if constexpr (std::is_same_v<TType, TOtherType>) {
            itr = mContainer.extract(mContainer.find(inObj));
        } else {
            itr = mContainer.extract(FIND(mContainer, inObj));
        }
        // Prefer move, but copy if not available
        if constexpr (std::is_move_constructible_v<TOtherType>) {
            inOtr.push(std::move(itr.value()));
        } else {
            inOtr.push(itr.value());
        }
    }

    template <typename TOtherContainerType>
    void append(const TSelfAssociativeContainer<TOtherContainerType>& inOtr) {
#ifdef __cpp_lib_containers_ranges
        mContainer.insert_range(SContainer::getSubcontainer(inOtr));
#else
        mContainer.insert(SContainer::getSubcontainer(inOtr).begin(), SContainer::getSubcontainer(inOtr).end());
#endif
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return mContainer; }
    const auto& getSubcontainer() const { return mContainer; }

    Super::Traits::template SubcontainerTypeComparison<> mContainer;
};

template <typename TType>
struct TContainerTraits<TPriorityMultiSet<TType>> {
protected:
    struct Comparison {
        bool operator()(const TType& a, const TType& b) const {
            return *sstl::getUnfurled(a) < *sstl::getUnfurled(b);
        }
    };
public:
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::multiset<TOtherType>;
    template<typename TOtherType = TType>
    using SubcontainerTypeComparison = std::multiset<TOtherType, Comparison>;
    using Iterator = typename SubcontainerTypeComparison<>::iterator;
    using ReverseIterator = typename SubcontainerTypeComparison<>::reverse_iterator;
    using ConstIterator = typename SubcontainerTypeComparison<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerTypeComparison<>::const_reverse_iterator;
    constexpr static auto ContainerType = EContainerType::SELF_ASSOCIATIVE;
    constexpr static bool bHasHashing = false;
    constexpr static bool bIsForwardOnly = false;
};

template <typename TType, typename... TArgs>
TPriorityMultiSet(TType, TArgs...) -> TPriorityMultiSet<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;