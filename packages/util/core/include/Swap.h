#pragma once

#include <type_traits>
#include <utility>
#include "Pair.h"

namespace Is {
    template <typename TType>
    concept Swappable = std::is_swappable_v<TType>;

    template <typename TType, typename TOtherType>
    concept SwappableWith = std::is_swappable_with_v<TType, TOtherType>;
}

namespace Is::NoThrow {
    template <typename TType>
    concept Swappable = std::is_nothrow_swappable_v<TType>;

    template <typename TType, typename TOtherType>
    concept SwappableWith = std::is_nothrow_swappable_with_v<TType, TOtherType>;
}

// The unqualified swap calls pick up a type's own swap, and fall back to std::swap
namespace Swap {
    template <Is::Swappable TType>
    constexpr void value(TType& lhs, TType& rhs)
    noexcept(Is::NoThrow::Swappable<TType>) {
        using std::swap;
        swap(lhs, rhs);
    }

    template <typename TType, typename TOtherType>
    requires Is::SwappableWith<TType&, TOtherType&>
    constexpr void value(TType& lhs, TOtherType& rhs)
    noexcept(Is::NoThrow::SwappableWith<TType&, TOtherType&>) {
        using std::swap;
        swap(lhs, rhs);
    }

    // Swaps member by member, so that each member's own swap is used
    template <Is::Swappable TKeyType, Is::Swappable TValueType>
    constexpr void value(TPair<TKeyType, TValueType>& lhs, TPair<TKeyType, TValueType>& rhs)
    noexcept(Is::NoThrow::Swappable<TKeyType> && Is::NoThrow::Swappable<TValueType>) {
        using std::swap;
        swap(lhs.first(), rhs.first());
        swap(lhs.second(), rhs.second());
    }
}
