#pragma once

#include <unordered_map>
#include "AssociativeContainer.h"
#include "Utils.h"
#include "cppns/util/core/InitializerList.h"

#ifdef USING_CPPNS_IO_ARCHIVE
#include "cppns/io/archive/HashArchive.h"
#endif

template <typename TKeyType, typename TValueType>
struct TMultiMap : TAssociativeContainer<TMultiMap<TKeyType, TValueType>> {

    using Super = TAssociativeContainer<TMultiMap>;

    template <typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    using TSubcontainerType = Super::template TSubcontainerType<TOtherKeyType, TOtherValueType>;

    TMultiMap() = default;

    template <typename TOtherValueType = TValueType>
    requires std::is_copy_constructible_v<TOtherValueType>
    TMultiMap(TInitializerList<TPair<TKeyType, TValueType>> init) {
        m_Container.reserve(init.size());
        for (auto& pair : init) {
            m_Container.emplace(pair.first(), pair.second());
        }
    }

    template <typename... TPairs>
    explicit TMultiMap(TPairs&&... args) {
        m_Container.reserve(sizeof...(TPairs));
        (m_Container.emplace(std::forward<typename TPairs::KeyType>(args.first()), std::forward<typename TPairs::ValueType>(args.second())), ...);
    }

    TMultiMap(const TSubcontainerType<>& otr): m_Container(otr) {}

    [[nodiscard]] size_t getSize() const {
        return m_Container.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return m_Container.empty();
    }

    [[nodiscard]] TPair<TKeyType, const TValueType&> top() const {
        return TPair<TKeyType, const TValueType&>{*m_Container.begin()};
    }

    [[nodiscard]] TPair<TKeyType, const TValueType&> bottom() const {
        auto itr = m_Container.end();
        std::advance(itr, -1);
        return TPair<TKeyType, const TValueType&>{*itr};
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

    bool isValid(const TKeyType& key) const {
        return m_Container.contains(key);
    }

    template <typename TOtherValueType>
    requires sutil::is_equality_comparable_v<TValueType, TOtherValueType>
    bool contains(const TOtherValueType& obj) const {
        return std::find_if(m_Container.begin(), m_Container.end(), [&obj](const std::pair<TKeyType, const TValueType&>& pair) {
            return pair.second == obj;
        }) != m_Container.end();
    }

    template <typename TOtherValueType>
    requires sutil::is_equality_comparable_v<TValueType, TOtherValueType>
    [[nodiscard]] TKeyType find(const TOtherValueType& obj) const {
        return std::find_if(m_Container.begin(), m_Container.end(), [&obj](const std::pair<TKeyType, const TValueType&>& pair) {
            return pair.second == obj;
        })->first;
    }

    TValueType& get(const TKeyType& key) {
        return m_Container.find(key)->second;
    }

    const TValueType& get(const TKeyType& key) const {
        return m_Container.find(key)->second;
    }

    void resize(const size_t amt, const std::function<TPair<TKeyType, TValueType>()>& func) {
        m_Container.reserve(amt);
        for (size_t i = getSize(); i < amt; ++i) {
            TPair<TKeyType, TValueType> pair = func();
            m_Container.emplace(std::forward<TKeyType>(pair.first()), std::forward<TValueType>(pair.second()));
        }
    }

    void reserve(size_t amt) {
        m_Container.reserve(amt);
    }

    TPair<TKeyType, const TValueType&> push()
    requires std::is_default_constructible_v<TKeyType> && std::is_default_constructible_v<TValueType> {
        m_Container.emplace();
        return top();
    }

    TValueType& push(const TKeyType& key)
    requires std::is_default_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{key, {}});
        return get(key);
    }

    TValueType& push(const TKeyType& key, const TValueType& value)
    requires std::is_copy_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{key, value});
        return get(key);
    }

    TValueType& push(const TKeyType& key, TValueType&& value)
    requires std::is_move_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{key, std::move(value)});
        return get(key);
    }

    void push(const TPair<TKeyType, TValueType>& pair)
    requires std::is_copy_constructible_v<TValueType> {
        m_Container.emplace(pair.first(), pair.second());
    }

    void push(TPair<TKeyType, TValueType>&& pair)
    requires std::is_move_constructible_v<TValueType> {
        m_Container.emplace(std::move(pair.first()), std::move(pair.second()));
    }

    void replace(const TKeyType& key, const TValueType& obj)
    requires std::is_copy_constructible_v<TValueType> {
        pop(key);
        push(TPair<TKeyType, TValueType>{key, obj});
    }

    void replace(const TKeyType& key, TValueType&& obj)
    requires std::is_move_constructible_v<TValueType> {
        pop(key);
        push(TPair<TKeyType, TValueType>{key, std::move(obj)});
    }

    void clear() {
        m_Container.clear();
    }

    void pop() {
        pop(m_Container.begin()->first);
    }

    void pop(const TKeyType& key) {
        m_Container.erase(key);
    }

    template <typename TOtherContainerType>
    void transfer(TAssociativeContainer<TOtherContainerType>& otr, const TKeyType& key) {
        auto itr = m_Container.extract(m_Container.find(key));
        // Prefer move, but copy if not available
        if constexpr (std::is_move_constructible_v<TValueType>) {
            otr.push(itr.key(), std::move(itr.mapped()));
        } else {
            otr.push(itr.key(), itr.mapped());
        }
    }

    template <typename TOtherContainerType>
    void append(const TAssociativeContainer<TOtherContainerType>& otr) {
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

template <typename TKeyType, typename TValueType>
struct TContainerTraits<TMultiMap<TKeyType, TValueType>> {
    using KeyType = TKeyType;
    using ValueType = TValueType;
    template<typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    using SubcontainerType = std::unordered_multimap<TOtherKeyType, TOtherValueType>;
    template<typename TOtherKeyType = TKeyType, typename TOtherValueType = TValueType>
    using SubcontainerTypeHasher = std::unordered_multimap<TOtherKeyType, TOtherValueType, TContainerHasher<TOtherKeyType>>;
    using Iterator = typename SubcontainerTypeHasher<>::iterator;
    using ReverseIterator = typename SubcontainerTypeHasher<>::iterator;
    using ConstIterator = typename SubcontainerTypeHasher<>::const_iterator;
    using ConstReverseIterator = typename SubcontainerTypeHasher<>::const_iterator;
    constexpr static auto ContainerType = EContainerType::ASSOCIATIVE;
    constexpr static bool bHasHashing = true;
    constexpr static bool bIsForwardOnly = false;
};

template <typename TKeyType, typename TValueType>
TMultiMap(TInitializerList<TPair<TKeyType, TValueType>>) -> TMultiMap<TKeyType, TValueType>;

template <typename TPair, typename... TPairs>
TMultiMap(TPair, TPairs...) -> TMultiMap<typename TPair::KeyType, typename TPair::ValueType>;