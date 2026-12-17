#pragma once

#include <cmath>
#include <concepts>
#include <limits>
#include <numbers>
#include <type_traits>

#include "cppns/util/traits/Traits.h"
#include "cppns/util/core/ErrorHandling.h"

namespace Error::Math {
    CREATE_ERROR_TYPE(IndexOutOfRange, "Index Out Of Range", "Index {} is out of range for a size of {}", Error::Runtime);
}

namespace Math {

    /*
     * Constants
     */

    template <Is::FloatingPoint TType = float>
    inline constexpr TType pi = std::numbers::pi_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType tau = TType(2) * std::numbers::pi_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType e = std::numbers::e_v<TType>;

    // The default tolerance used by isNearlyEqual and isNearlyZero
    // Floating point values have looser tolerance due to accuracy
    template <Is::FloatingPoint TType = float>
    inline constexpr TType tolerance = std::is_same_v<TType, float> ? TType(1e-5) : TType(1e-9);

    // Note: fallback breaks if using fast-math, use c++23
    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr bool isNaN(TType inValue) {
        if constexpr (Is::FloatingPoint<TType>) {
#if defined(__cpp_lib_constexpr_cmath) && __cpp_lib_constexpr_cmath >= 202202L
            return std::isnan(inValue);
#else
            return inValue != inValue;
#endif
        } else {
            return false;
        }
    }

    // Note: fallback breaks if using fast-math, use c++23
    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr bool isInfinity(TType inValue) {
        if constexpr (Is::FloatingPoint<TType>) {
#if defined(__cpp_lib_constexpr_cmath) && __cpp_lib_constexpr_cmath >= 202202L
            return std::isinf(inValue);
#else
            constexpr auto infinity = std::numeric_limits<TType>::infinity();
            return inValue == infinity || inValue == -infinity;
        } else {
            return false;
        }
#endif
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr bool isReal(TType inValue) {
        return !isNaN(inValue) && !isInfinity(inValue);
    }

    /*
     * Conversions
     */

    // Whether every value of TFrom is held exactly by TTo, so converting can never lose information (float to double,
    // int16 to int32, int32 to double, ...). Used to decide which implicit conversions TVec and TMat allow.
    template <Is::Arithmetic TFrom, Is::Arithmetic TTo>
    [[nodiscard]] constexpr bool isLosslessConversion() {
        using FromLimits = std::numeric_limits<TFrom>;
        using ToLimits = std::numeric_limits<TTo>;

        if constexpr (Is::FloatingPoint<TFrom>) {
            // A floating point value can only be held exactly by an equal or wider floating point type
            return Is::FloatingPoint<TTo>
                && ToLimits::digits >= FromLimits::digits
                && ToLimits::max_exponent >= FromLimits::max_exponent;
        } else if constexpr (Is::FloatingPoint<TTo>) {
            // The mantissa must be able to hold every bit of the integer
            return ToLimits::digits >= FromLimits::digits;
        } else {
            // A signed value can't be held by an unsigned type, and the target needs at least as many value bits
            return (!FromLimits::is_signed || ToLimits::is_signed) && ToLimits::digits >= FromLimits::digits;
        }
    }

    template <typename TFrom, typename TTo>
    concept LosslessConvertible = Is::Arithmetic<TFrom> && Is::Arithmetic<TTo> && isLosslessConversion<TFrom, TTo>();

    /*
     * Basic operations
     */

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType abs(const TType inValue) {
        if constexpr (std::is_unsigned_v<TType>) {
            return inValue;
        } else {
            if constexpr (Is::FloatingPoint<TType>) {
                return inValue <= TType(0) ? TType(0) - inValue : inValue;
            } else {
                return inValue < TType(0) ? static_cast<TType>(-inValue) : inValue;
            }
        }
    }

    // Returns -1, 0 or 1
    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType sign(const TType inValue) {
        if constexpr (std::is_unsigned_v<TType>) {
            return inValue > TType(0) ? TType(1) : TType(0);
        } else {
            return inValue > TType(0) ? TType(1) : inValue < TType(0) ? TType(-1) : TType(0);
        }
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType min(const TType inA, const TType inB) {
        return inB < inA ? inB : inA;
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType max(const TType inA, const TType inB) {
        return inA < inB ? inB : inA;
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType clamp(const TType inValue, const TType inMin, const TType inMax) {
        return min(max(inValue, inMin), inMax);
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TType square(const TType inValue) {
        if constexpr (Is::FloatingPoint<TType>) {
            return inValue * inValue;
        } else {
            // Multiply in an unsigned type at least as wide as 'unsigned' to avoid overflow
            using TWork = std::make_unsigned_t<std::common_type_t<TType, unsigned>>;
            return static_cast<TType>(static_cast<TWork>(inValue) * static_cast<TWork>(inValue));
        }
    }

    // Linear interpolation, exact at both inT = 0 and inT = 1
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType lerp(const TType inA, const TType inB, const TType inT) {
        return inA * (TType(1) - inT) + inB * inT;
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType radians(const TType inDegrees) {
        return inDegrees * (pi<TType> / TType(180));
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType degrees(const TType inRadians) {
        return inRadians * (TType(180) / pi<TType>);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType sqrt(const TType inValue) {
        // Use std::sqrt if runtime, otherwise use Newton-Raphson
        if (!std::is_constant_evaluated()) {
            return std::sqrt(inValue);
        }

        // NaN or negative
        if (isNaN(inValue) || inValue < TType(0)) {
            return std::numeric_limits<TType>::quiet_NaN();
        }

        // Can't sqrt 0 or infinity
        if (inValue == TType(0) ||  isInfinity(inValue)) {
            return inValue;
        }

        // Scale the input into [1, 4) by powers of 4, tracking the matching power of 2 for the root. Scaling by powers
        // of 2 is exact, and it keeps Newton's method to a handful of steps for any exponent (including the
        // +-16384 range of 80/128-bit long double).
        constexpr TType bigStep = TType(18446744073709551616.0); // 2^64
        constexpr TType bigStepRoot = TType(4294967296.0); // 2^32

        TType value = inValue;
        TType scale = TType(1);

        while (value >= bigStep) {
            value /= bigStep;
            scale *= bigStepRoot;
        }
        while (value < TType(1) / bigStep) {
            value *= bigStep;
            scale /= bigStepRoot;
        }
        while (value >= TType(4)) {
            value /= TType(4);
            scale *= TType(2);
        }
        while (value < TType(1)) {
            value *= TType(4);
            scale /= TType(2);
        }

        // Starting at or above the root means each step moves down towards it
        TType current = value;
        TType previous = TType(0);

        for (int i = 0; i < 64; ++i) {
            const TType next = TType(0.5) * (current + value / current);

            // Converged, or rounding is bouncing between two neighboring values
            if (next == current || next == previous) {
                current = min(current, next);
                break;
            }

            previous = current;
            current = next;
        }

        return current * scale;
    }

    /*
     * Comparison
     */

    // Compares with a tolerance that is absolute near zero and relative to the inputs' magnitude away from it
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNearlyEqual(const TType inA, const TType inB, const TType inTolerance = tolerance<TType>) {
        // Also handles matching infinities
        if (inA == inB) {
            return true;
        }

        // Otherwise an infinity would make the tolerance infinite too, and NaN is never equal to anything
        if (!isReal(inA) || !isReal(inB)) {
            return false;
        }

        return abs(inA - inB) <= inTolerance * max(TType(1), max(abs(inA), abs(inB)));
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNearlyZero(const TType inValue, const TType inTolerance = tolerance<TType>) {
        return abs(inValue) <= inTolerance;
    }
}
