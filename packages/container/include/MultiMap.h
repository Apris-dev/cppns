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
    TMultiMap(TInitializerList<TPair<TKeyType, TValueType>> inInit) {
        mContainer.reserve(inInit.size());
        for (auto& pair : inInit) {
            mContainer.emplace(pair.first(), pair.second());
        }
    }

    template <typename... TPairs>
    explicit TMultiMap(TPairs&&... inArgs) {
        mContainer.reserve(sizeof...(TPairs));
        (mContainer.emplace(std::forward<typename TPairs::KeyType>(inArgs.first()), std::forward<typename TPairs::ValueType>(inArgs.second())), ...);
    }

    TMultiMap(const TSubcontainerType<>& inOtr): mContainer(inOtr) {}

    [[nodiscard]] size_t getSize() const {
        return mContainer.size();
    }

    [[nodiscard]] bool isEmpty() const {
        return mContainer.empty();
    }

    [[nodiscard]] TPair<TKeyType, const TValueType&> top() const {
        return TPair<TKeyType, const TValueType&>{*mContainer.begin()};
    }

    [[nodiscard]] TPair<TKeyType, const TValueType&> bottom() const {
        auto itr = mContainer.end();
        std::advance(itr, -1);
        return TPair<TKeyType, const TValueType&>{*itr};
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

    bool isValid(const TKeyType& inKey) const {
        return mContainer.contains(inKey);
    }

    template <typename TOtherValueType>
    requires sutil::is_equality_comparable_v<TValueType, TOtherValueType>
    bool contains(const TOtherValueType& inObj) const {
        return std::find_if(mContainer.begin(), mContainer.end(), [&inObj](const std::pair<TKeyType, const TValueType&>& inPair) {
            return inPair.second == inObj;
        }) != mContainer.end();
    }

    template <typename TOtherValueType>
    requires sutil::is_equality_comparable_v<TValueType, TOtherValueType>
    [[nodiscard]] TKeyType find(const TOtherValueType& inObj) const {
        return std::find_if(mContainer.begin(), mContainer.end(), [&inObj](const std::pair<TKeyType, const TValueType&>& inPair) {
            return inPair.second == inObj;
        })->first;
    }

    TValueType& get(const TKeyType& inKey) {
        return mContainer.find(inKey)->second;
    }

    const TValueType& get(const TKeyType& inKey) const {
        return mContainer.find(inKey)->second;
    }

    void resize(const size_t inAmt, const std::function<TPair<TKeyType, TValueType>()>& inFunc) {
        mContainer.reserve(inAmt);
        for (size_t i = getSize(); i < inAmt; ++i) {
            TPair<TKeyType, TValueType> pair = inFunc();
            mContainer.emplace(std::forward<TKeyType>(pair.first()), std::forward<TValueType>(pair.second()));
        }
    }

    void reserve(size_t inAmt) {
        mContainer.reserve(inAmt);
    }

    TPair<TKeyType, const TValueType&> push()
    requires std::is_default_constructible_v<TKeyType> && std::is_default_constructible_v<TValueType> {
        mContainer.emplace();
        return top();
    }

    TValueType& push(const TKeyType& inKey)
    requires std::is_default_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{inKey, {}});
        return get(inKey);
    }

    TValueType& push(const TKeyType& inKey, const TValueType& inValue)
    requires std::is_copy_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{inKey, inValue});
        return get(inKey);
    }

    TValueType& push(const TKeyType& inKey, TValueType&& inValue)
    requires std::is_move_constructible_v<TValueType> {
        push(TPair<TKeyType, TValueType>{inKey, std::move(inValue)});
        return get(inKey);
    }

    void push(const TPair<TKeyType, TValueType>& inPair)
    requires std::is_copy_constructible_v<TValueType> {
        mContainer.emplace(inPair.first(), inPair.second());
    }

    void push(TPair<TKeyType, TValueType>&& inPair)
    requires std::is_move_constructible_v<TValueType> {
        mContainer.emplace(std::move(inPair.first()), std::move(inPair.second()));
    }

    void replace(const TKeyType& inKey, const TValueType& inObj)
    requires std::is_copy_constructible_v<TValueType> {
        pop(inKey);
        push(TPair<TKeyType, TValueType>{inKey, inObj});
    }

    void replace(const TKeyType& inKey, TValueType&& inObj)
    requires std::is_move_constructible_v<TValueType> {
        pop(inKey);
        push(TPair<TKeyType, TValueType>{inKey, std::move(inObj)});
    }

    void clear() {
        mContainer.clear();
    }

    void pop() {
        pop(mContainer.begin()->first);
    }

    void pop(const TKeyType& inKey) {
        mContainer.erase(inKey);
    }

    template <typename TOtherContainerType>
    void transfer(TAssociativeContainer<TOtherContainerType>& inOtr, const TKeyType& inKey) {
        auto itr = mContainer.extract(mContainer.find(inKey));
        // Prefer move, but copy if not available
        if constexpr (std::is_move_constructible_v<TValueType>) {
            inOtr.push(itr.key(), std::move(itr.mapped()));
        } else {
            inOtr.push(itr.key(), itr.mapped());
        }
    }

    template <typename TOtherContainerType>
    void append(const TAssociativeContainer<TOtherContainerType>& inOtr) {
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