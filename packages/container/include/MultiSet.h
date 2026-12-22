#pragma once

#include <unordered_set>
#include "SelfAssociativeContainer.h"
#include "Utils.h"
#include "cppns/util/core/InitializerList.h"

#ifdef USING_CPPNS_IO_ARCHIVE
#include "cppns/io/archive/HashArchive.h"
#endif

template <typename TType>
struct TMultiSet : TSelfAssociativeContainer<TMultiSet<TType>> {

    using Super = TSelfAssociativeContainer<TMultiSet>;

    template <typename TOtherType = TType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherType>;

    TMultiSet() = default;

    template <typename TOtherType = TType>
    requires std::is_copy_constructible_v<TOtherType>
    TMultiSet(TInitializerList<TType> inInit): mContainer(inInit) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TMultiSet(TArgs&&... inArgs) {
        mContainer.reserve(sizeof...(TArgs));
        (mContainer.emplace(std::forward<TArgs>(inArgs)), ...);
    }

    TMultiSet(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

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
        std::advance(itr, -1);
        return *itr;
    }

    [[nodiscard]] typename Super::Iterator begin() noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] typename Super::ConstIterator begin() const noexcept {
        return mContainer.begin();
    }

    [[nodiscard]] typename Super::Iterator end() noexcept {
        return mContainer.end();
    }

    [[nodiscard]] typename Super::ConstIterator end() const noexcept {
        return mContainer.end();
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

    void reserve(const size_t inAmt) {
        mContainer.reserve(inAmt);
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

    Super::Traits::template SubcontainerTypeHasher<> mContainer;
};

template <typename TType>
struct TContainerTraits<TMultiSet<TType>> {
    using Type = TType;
    template<typename TOtherType = TType>
    using SubcontainerType = std::unordered_multiset<TOtherType>;
    template<typename TOtherType = TType>
    using SubcontainerTypeHasher = std::unordered_multiset<TOtherType, TContainerHasher<TOtherType>>;
    using Iterator = typename SubcontainerTypeHasher<>::iterator;
    using ReverseIterator = typename SubcontainerTypeHasher<>::iterator;
    using ConstIterator = typename SubcontainerTypeHasher<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerTypeHasher<>::const_iterator;
    constexpr static auto ContainerType = EContainerType::SELF_ASSOCIATIVE;
    constexpr static bool bHasHashing = true;
    constexpr static bool bIsForwardOnly = false;
};

template <typename TType, typename... TArgs>
TMultiSet(TType, TArgs...) -> TMultiSet<typename sstl::EnforceConvertible<TType, TArgs...>::Type>;
