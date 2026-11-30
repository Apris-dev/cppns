#pragma once

#include <type_traits>
#include <string>

#include "cppns/container/Vector.h"

namespace Memory {

    template <typename TType>
    struct Tag {};

    struct View;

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
    constexpr Resource marshal(TType&& inValue, Tag<Resource>) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return {
            .data = std::addressof(inValue),
            .size = sizeof(inValue)
        };
    }

    template <typename TType>
    requires std::is_enum_v<std::remove_cvref_t<TType>>
    constexpr Resource marshal(TType&& inEnum, Tag<Resource>) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return {
            .data = std::addressof(inEnum),
            .size = sizeof(std::underlying_type_t<std::remove_cvref_t<TType>>)
        };
    }

    template <typename TChar>
    constexpr Resource marshal(const std::basic_string_view<TChar> inValue, Tag<Resource>) {
        return {
            .data = inValue.data(),
            .size = inValue.size() * sizeof(TChar)
        };
    }

    template <typename TChar>
    requires is_char_v<TChar>
    constexpr Resource marshal(const std::basic_string<TChar>& inValue, Tag<Resource>) {
        return marshal(std::basic_string_view<TChar>(inValue), Tag<Resource>{});
    }
    
    template <typename TChar>
    requires is_char_v<TChar>
    constexpr Resource marshal(std::basic_string<TChar>&&, Tag<Resource>) = delete;

    template <typename TArray>
    requires is_char_v<std::remove_extent_t<std::remove_reference_t<TArray>>>
          && std::is_array_v<std::remove_reference_t<TArray>>
    constexpr Resource marshal(TArray&& inValue, Tag<Resource>) {
        static_assert(std::is_lvalue_reference_v<TArray&&>, "Cannot bind to a temporary.");
        using TChar = std::remove_cv_t<std::remove_extent_t<std::remove_reference_t<TArray>>>;
        return marshal(std::basic_string_view<TChar>(inValue), Tag<Resource>{});
    }

    template <typename TPtr>
    requires std::is_pointer_v<std::remove_cvref_t<TPtr>>
          && is_char_v<std::remove_pointer_t<std::remove_cvref_t<TPtr>>>
    constexpr Resource marshal(TPtr&& inValue, Tag<Resource>) {
        static_assert(std::is_lvalue_reference_v<TPtr&&>, "Cannot bind to a temporary.");
        using TChar = std::remove_cv_t<std::remove_pointer_t<std::remove_cvref_t<TPtr>>>;
        return marshal(std::basic_string_view<TChar>(inValue), Tag<Resource>{});
    }

    template<typename From>
    concept is_resource_marshalable_v =
    requires (const From& from) {
        { marshal(from, Tag<Resource>{}) } -> std::same_as<Resource>;
    };

    template<typename From>
    concept is_view_marshalable_v =
    requires (const From& from) {
        { marshal(from, Tag<View>{}) } -> std::same_as<View>;
    };

    template<typename From>
    concept is_marshalable_v = is_resource_marshalable_v<From> || is_view_marshalable_v<From>;

    struct View {
        TVector<Resource> memory;

        // Allow views to be constructed from resources and other views
        template <typename TType>
        requires is_marshalable_v<std::remove_cvref_t<TType>>
        constexpr friend View& operator<<(View& inView, TType&& inValue) {
            static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
            using TClean = std::remove_cvref_t<TType>;
            if constexpr (is_resource_marshalable_v<TClean>) {
                inView.memory.push(marshal(inValue, Tag<Resource>{}));
            } else {
                const View nested = marshal(inValue, Tag<View>{});
                inView.memory.append(nested.memory);
            }
            return inView;
        }
    };

    template <typename TType>
    requires is_resource_marshalable_v<std::remove_cvref_t<TType>>
    constexpr Resource get(TType&& inValue) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return marshal(std::forward<TType>(inValue), Tag<Resource>{});
    }

    template <typename TType>
    requires is_view_marshalable_v<std::remove_cvref_t<TType>>
    constexpr View get(TType&& inValue) {
        static_assert(std::is_lvalue_reference_v<TType&&>, "Cannot bind to a temporary.");
        return marshal(std::forward<TType>(inValue), Tag<View>{});
    }
}
