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
    TMultiSet(TInitializerList<TType> init): m_Container(init) {}

    template <typename... TArgs>
    requires std::conjunction_v<std::is_constructible<TType, TArgs>...>
    explicit TMultiSet(TArgs&&... args) {
        m_Container.reserve(sizeof...(TArgs));
        (m_Container.emplace(std::forward<TArgs>(args)), ...);
    }

    TMultiSet(const TSubcontainerType<>& otr): m_Container(otr) {}

    [[nodiscard]] size_t getSize() const {
        return m_Container.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return m_Container.empty();
    }

    [[nodiscard]] const TType& top() const {
        return *m_Container.begin();
    }

    [[nodiscard]] const TType& bottom() const {
        auto itr = m_Container.end();
        std::advance(itr, -1);
        return *itr;
    }

    [[nodiscard]] typename Super::Iterator begin() noexcept {
        return m_Container.begin();
    }

    [[nodiscard]] typename Super::ConstIterator begin() const noexcept {
        return m_Container.begin();
    }

    [[nodiscard]] typename Super::Iterator end() noexcept {
        return m_Container.end();
    }

    [[nodiscard]] typename Super::ConstIterator end() const noexcept {
        return m_Container.end();
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    bool contains(const TOtherType& obj) const {
        if constexpr (std::is_same_v<TType, TOtherType>) {
            return m_Container.contains(obj);
        } else {
            return CONTAINS(m_Container, obj);
        }
    }

    void resize(const size_t amt)
    requires std::is_default_constructible_v<TType> {
        for (size_t i = getSize(); i < amt; ++i) {
            m_Container.emplace();
        }
    }

    void resize(const size_t amt, const std::function<TType()>& func) {
        for (size_t i = getSize(); i < amt; ++i) {
            m_Container.emplace(std::forward<TType>(func()));
        }
    }

    void reserve(const size_t amt) {
        m_Container.reserve(amt);
    }

    const TType& push()
    requires std::is_default_constructible_v<TType> {
        m_Container.emplace();
        return top();
    }

    void push(const TType& obj)
    requires std::is_copy_constructible_v<TType> {
        m_Container.emplace(obj);
    }

    void push(TType&& obj)
    requires std::is_move_constructible_v<TType> {
        m_Container.emplace(std::move(obj));
    }

    void replace(const TType& tgt, const TType& obj)
    requires std::is_copy_constructible_v<TType> {
        // Since this container is unordered, replacing doesn't need to set at the same index
        pop(tgt);
        m_Container.insert(obj);
    }

    void replace(const TType& tgt, TType&& obj)
    requires std::is_move_constructible_v<TType> {
        pop(tgt);
        m_Container.insert(std::move(obj));
    }

    void clear() {
        m_Container.clear();
    }

    void pop() {
        m_Container.erase(m_Container.begin());
    }

    template <typename TOtherType>
    requires sutil::is_equality_comparable_v<TType, TOtherType>
    void erase(const TOtherType& obj) {
        if constexpr (std::is_same_v<TType, TOtherType>) {
            m_Container.erase(obj);
        } else {
            ERASE(m_Container, obj);
        }
    }

    // Moves an object from this to container otr
    template <typename TOtherContainerType, typename TOtherType>
    void transfer(TSelfAssociativeContainer<TOtherContainerType>& otr, TOtherType& obj) {
        if (!this->contains(obj)) return;
        typename decltype(m_Container)::node_type itr;
        if constexpr (std::is_same_v<TType, TOtherType>) {
            itr = m_Container.extract(m_Container.find(obj));
        } else {
            itr = m_Container.extract(FIND(m_Container, obj));
        }
        // Prefer move, but copy if not available
        if constexpr (std::is_move_constructible_v<TOtherType>) {
            otr.push(std::move(itr.value()));
        } else {
            otr.push(itr.value());
        }
    }

    template <typename TOtherContainerType>
    void append(const TSelfAssociativeContainer<TOtherContainerType>& otr) {
#ifdef __cpp_lib_containers_ranges
        m_Container.insert_range(SContainer::getSubcontainer(otr));
#else
        m_Container.insert(SContainer::getSubcontainer(otr).begin(), SContainer::getSubcontainer(otr).end());
#endif
    }

protected:

    friend struct SContainer;

    auto& getSubcontainer() { return m_Container; }
    const auto& getSubcontainer() const { return m_Container; }

    Super::Traits::template SubcontainerTypeHasher<> m_Container;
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
