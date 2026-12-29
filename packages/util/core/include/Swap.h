#pragma once

#include <utility>
#include "Pair.h"

namespace Is {
    template <typename TType>
    concept Swappable = std::is_swappable_v<TType>;

    template <typename TType, typename TOtherType>
    concept SwappableWith = std::is_swappable_with_v<TType, TOtherType>;
}

namespace Swap {
    template <Is::Swappable TType>
    constexpr void value(TType& lhs, TType& rhs) {
        std::swap(lhs, rhs);
    }

    template <typename TType, typename TOtherType>
    requires Is::SwappableWith<TType, TOtherType>
    constexpr void value(TType& lhs, TOtherType& rhs) {
        std::swap(lhs, rhs);
    }

    template <Is::Swappable TType>
    constexpr void value(TPair<TType, TType>& lhs, TPair<TType, TType>& rhs) {
        std::swap(lhs.first(), rhs.first());
        std::swap(lhs.second(), rhs.second());
    }

    template <typename TType, typename TOtherType>
    requires Is::SwappableWith<TType, TOtherType>
    constexpr void value(TPair<TType, TType>& lhs, TPair<TType, TType>& rhs) {
        std::swap(lhs.first(), rhs.first());
        std::swap(lhs.second(), rhs.second());
    }
}