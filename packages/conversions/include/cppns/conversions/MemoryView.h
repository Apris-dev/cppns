#pragma once

#include <type_traits>
#include <string>

#include "cppns/container/Vector.h"

namespace Memory {
    struct Resource {
        const void* data;
        size_t size;
    };

    template <typename TType, typename... TArgs>
    constexpr bool any_of_v = (std::is_same_v<TType, TArgs> || ...);

    template <typename TType>
    constexpr bool is_char_v = any_of_v<std::remove_cv_t<TType>, char, signed char, unsigned char, wchar_t,
#ifdef __cpp_char8_t
        char8_t,
#endif
        char16_t, char32_t>;

    template <typename TType>
    requires std::is_arithmetic_v<std::remove_cvref_t<TType>>
    constexpr Resource marshal(TType&& inValue) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return {
            .data = std::addressof(inValue),
            .size = sizeof(inValue)
        };
    }

    template <typename TType>
    requires std::is_enum_v<std::remove_cvref_t<TType>>
    constexpr Resource marshal(TType&& inEnum) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return {
            .data = std::addressof(inEnum),
            .size = sizeof(std::underlying_type_t<std::remove_cvref_t<TType>>)
        };
    }

    template <typename TChar>
    constexpr Resource marshal(const std::basic_string_view<TChar> inValue) {
        return {
            .data = inValue.data(),
            .size = inValue.size() * sizeof(TChar)
        };
    }

    template <typename TChar>
    requires is_char_v<TChar>
    constexpr Resource marshal(const std::basic_string<TChar>& inValue) {
        return marshal(std::basic_string_view<TChar>(inValue));
    }
    
    template <typename TChar>
    requires is_char_v<TChar>
    constexpr Resource marshal(std::basic_string<TChar>&&) = delete;

    template <typename TArray>
    requires is_char_v<std::remove_extent_t<std::remove_reference_t<TArray>>>
          && std::is_array_v<std::remove_reference_t<TArray>>
    constexpr Resource marshal(TArray&& inValue) {
        static_assert(std::is_lvalue_reference_v<TArray&&>, "Cannot bind to a temporary.");
        using TChar = std::remove_cv_t<std::remove_extent_t<std::remove_reference_t<TArray>>>;
        return marshal(std::basic_string_view<TChar>(inValue));
    }

    template <typename TPtr>
    requires std::is_pointer_v<std::remove_cvref_t<TPtr>>
          && is_char_v<std::remove_pointer_t<std::remove_cvref_t<TPtr>>>
    constexpr Resource marshal(TPtr&& inValue) {
        static_assert(std::is_lvalue_reference_v<TPtr&&>, "Cannot bind to a temporary.");
        using TChar = std::remove_cv_t<std::remove_pointer_t<std::remove_cvref_t<TPtr>>>;
        return marshal(std::basic_string_view<TChar>(inValue));
    }

    template<typename From>
    concept is_marshalable_v =
    requires (const From& from) {
        { marshal(from) } -> std::same_as<Resource>;
    };

    struct View {
        TVector<Resource> memory;

        template <typename TType>
        requires is_marshalable_v<std::remove_cvref_t<TType>>
        constexpr friend View& operator<<(View& inView, TType&& inValue) {
            static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
            inView.memory.push(marshal(inValue));
            return inView;
        }
    };

    template<typename From>
    concept can_breakdown_v =
    requires (const From& from) {
       { breakdown(from) } -> std::same_as<View>;
    };

    template<typename From>
    concept can_get_v = is_marshalable_v<From> || can_breakdown_v<From>;

    template <typename TType>
    requires can_get_v<std::remove_cvref_t<TType>>
    constexpr View get(TType&& inValue) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        if constexpr (is_marshalable_v<std::remove_cvref_t<TType>>) {
            View outView;
            outView << inValue;
            return outView;
        } else {
            return breakdown(inValue);
        }
    }
}
