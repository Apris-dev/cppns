#pragma once

#include <bit>
#include <cmath>
#include <concepts>
#include <limits>
#include <numbers>
#include <type_traits>

#include "cppns/util/traits/Traits.h"
#include "cppns/util/core/ErrorHandling.h"
#include "cppns/math/core/Number.h"

namespace Error::Math {
    CREATE_ERROR_TYPE(IndexOutOfRange, "Index Out Of Range", "Index {} is out of range for a size of {}", Error::Runtime);
    CREATE_ERROR_TYPE(TrigArgumentTooLarge, "Trig Argument Too Large", "{} is too large for compile-time sin/cos/tan, which supports magnitudes up to {}", Error::Runtime);
}

namespace Math {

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
            constexpr auto infinity = Limits::infinity<TType>;
            return inValue == infinity || inValue == -infinity;
#endif
        } else {
            return false;
        }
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
        if constexpr (Is::FloatingPoint<TFrom>) {
            // A floating point value can only be held exactly by an equal or wider floating point type
            return Is::FloatingPoint<TTo>
                && Limits::digits<TTo> >= Limits::digits<TFrom>
                && Limits::maxExponent<TTo> >= Limits::maxExponent<TFrom>;
        } else if constexpr (Is::FloatingPoint<TTo>) {
            // The mantissa must be able to hold every bit of the integer
            return Limits::digits<TTo> >= Limits::digits<TFrom>;
        } else {
            // A signed value can't be held by an unsigned type, and the target needs at least as many value bits
            return (!Limits::isSigned<TFrom> || Limits::isSigned<TTo>) && Limits::digits<TTo> >= Limits::digits<TFrom>;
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
        return inDegrees * (Constants::pi<TType> / TType(180));
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType degrees(const TType inRadians) {
        return inRadians * (TType(180) / Constants::pi<TType>);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType sqrt(const TType inValue) {
        // Use std::sqrt if runtime, otherwise use Newton-Raphson
        if (!std::is_constant_evaluated()) {
            return std::sqrt(inValue);
        }

        // NaN or negative
        if (isNaN(inValue) || inValue < TType(0)) {
            return Limits::nan<TType>;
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
     * Trigonometry, in radians. At runtime these call std::, the platform's own implementation. std:: trig isn't
     * constexpr until C++26, so during constant evaluation they use the portable versions in Math::Portable instead.
     * The two can differ in the last bit or so, so compare compile-time and runtime results with isNearlyEqual.
     */

    namespace Portable {

        // The type the compile-time versions calculate in. Working wider than TType means the result only rounds once,
        // at the end: float works in double, and double in long double (which is only wider on some platforms). Other
        // types, like long double or C++23's std::float128_t, work in themselves since nothing standard is wider.
        template <Is::FloatingPoint TType>
        using TWork = std::conditional_t<std::is_same_v<TType, float>, double,
                      std::conditional_t<std::is_same_v<TType, double>, long double, TType>>;

        // The largest magnitude sin, cos and tan accept during constant evaluation (2^22, about 4 million radians).
        // Beyond it the multiple of pi/2 removed by reduceHalfPi can no longer be subtracted exactly.
        inline constexpr double maxTrigArgument = 4194304.0;

        // Whether inValue has its sign bit set, which unlike inValue < 0 is also true for -0
        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr bool hasSignBit(const TType inValue) {
            if (inValue != TType(0)) {
                return inValue < TType(0);
            }

            // Only a zero needs its bits read. Converting to double keeps the sign of a zero, and double has a fixed
            // layout to bit_cast (long double can contain padding).
            return (std::bit_cast<uint64>(static_cast<double>(inValue)) >> 63) != 0;
        }

        // pi/2 to more decimal digits than any supported TWorkType needs (enough for well beyond 113-bit quad
        // precision). Deliberately not Constants::pi<TWorkType> / 2: a numeric literal is converted to TWorkType by
        // the compiler's own arbitrary-precision frontend arithmetic, so it's correctly rounded for whatever format
        // long double has on the target, regardless of whether the standard library's std::numbers implementation for
        // long double is fully precise. It isn't on every platform (see getHalfPiError below).
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] consteval TWorkType getHalfPi() {
            return static_cast<TWorkType>(1.570796326794896619231321691639751442098584699687552910487472296153908203143104L);
        }

        // The exact pi/2 minus TWorkType's rounded pi/2, for each IEEE format's significand size (calculated exactly from
        // 100 digits of pi with rational arithmetic)
        template <Is::FloatingPoint TType>
        [[nodiscard]] consteval TType getHalfPiError() {
            constexpr int digits = Limits::digits<TType>;
            if constexpr (digits == 53) {
                // double, and long double on MSVC, Apple arm64 and 32-bit ARM
                return static_cast<TType>(6.1232339957367658861303296613750053e-17L);
            } else if constexpr (digits == 64) {
                // 80-bit x87 long double (x86 Linux, MinGW, Intel macOS)
                return static_cast<TType>(-2.5082788063341660117786635401653785e-20L);
            } else if constexpr (digits == 113) {
                // 128-bit long double (arm64 Linux) and std::float128_t
                return static_cast<TType>(4.3359050650618905123985220130216760e-35L);
            } else {
                // An unknown format. Without the correction, sin/cos/tan lose accuracy as the angle grows, by about
                // TWorkType's precision of pi/2 for every multiple of pi/2 removed.
                return TType(0);
            }
        }

        template <Is::FloatingPoint TWorkType>
        struct SReducedAngle {
            // In about [-pi/4, pi/4]
            TWorkType mRemainder;
            // Which multiple of pi/2 was removed, modulo 4
            int64 mQuadrant;
        };

        // Removes the nearest multiple of pi/2 from inValue (Cody-Waite reduction). pi/2 is split into a high part with
        // 31 significant bits, so k * high is exact for any k below 2^22, the rest of TWorkType's pi/2, and that
        // value's own rounding error. Subtracting them in turn keeps the remainder accurate.
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr SReducedAngle<TWorkType> reduceHalfPi(const TWorkType inValue) {
            constexpr TWorkType halfPi = getHalfPi<TWorkType>();
            constexpr TWorkType scale = TWorkType(1073741824.0); // 2^30
            constexpr TWorkType high = static_cast<TWorkType>(static_cast<int64>(halfPi * scale)) / scale;
            constexpr TWorkType middle = halfPi - high;
            constexpr TWorkType low = getHalfPiError<TWorkType>();

            const TWorkType quotient = inValue / halfPi;
            const int64 multiple = static_cast<int64>(quotient < TWorkType(0) ? quotient - TWorkType(0.5) : quotient + TWorkType(0.5));
            const auto multipleValue = static_cast<TWorkType>(multiple);

            // Two's complement, so this is also correct for negative multiples
            return {((inValue - multipleValue * high) - multipleValue * middle) - multipleValue * low, multiple & 3};
        }

        // Taylor series, for |inValue| <= pi/4. Adds terms until they stop changing the result.
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr TWorkType sinSeries(const TWorkType inValue) {
            const TWorkType negativeSquared = -(inValue * inValue);
            TWorkType term = inValue;
            TWorkType sum = inValue;
            for (int n = 1; n < 64; ++n) {
                term *= negativeSquared / static_cast<TWorkType>((2 * n) * (2 * n + 1));
                const TWorkType next = sum + term;
                if (next == sum) {
                    break;
                }
                sum = next;
            }
            return sum;
        }

        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr TWorkType cosSeries(const TWorkType inValue) {
            const TWorkType negativeSquared = -(inValue * inValue);
            TWorkType term = TWorkType(1);
            TWorkType sum = TWorkType(1);
            for (int n = 1; n < 64; ++n) {
                term *= negativeSquared / static_cast<TWorkType>((2 * n - 1) * (2 * n));
                const TWorkType next = sum + term;
                if (next == sum) {
                    break;
                }
                sum = next;
            }
            return sum;
        }

        // Taylor series, for |inValue| <= tan(pi/8)
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr TWorkType atanSeries(const TWorkType inValue) {
            const TWorkType negativeSquared = -(inValue * inValue);
            TWorkType power = inValue;
            TWorkType sum = inValue;
            for (int n = 1; n < 256; ++n) {
                power *= negativeSquared;
                const TWorkType next = sum + power / static_cast<TWorkType>(2 * n + 1);
                if (next == sum) {
                    break;
                }
                sum = next;
            }
            return sum;
        }

        // atan for inValue >= 0, reduced into the series' range by atan(x) = pi/2 - atan(1/x) and
        // atan(x) = pi/4 + atan((x - 1) / (x + 1))
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr TWorkType atanPositive(const TWorkType inValue) {
            constexpr TWorkType tanEighthPi = Constants::sqrt2<TWorkType> - TWorkType(1);

            if (inValue > TWorkType(1)) {
                return Constants::pi<TWorkType> / TWorkType(2) - atanPositive(TWorkType(1) / inValue);
            }
            if (inValue > tanEighthPi) {
                return Constants::pi<TWorkType> / TWorkType(4) + atanSeries((inValue - TWorkType(1)) / (inValue + TWorkType(1)));
            }
            return atanSeries(inValue);
        }

        // atan2 in the work type, following std::atan2 for zeros, infinities and the signs of zero
        template <Is::FloatingPoint TWorkType>
        [[nodiscard]] constexpr TWorkType atan2Work(const TWorkType inY, const TWorkType inX) {
            constexpr TWorkType piValue = Constants::pi<TWorkType>;

            if (isNaN(inY) || isNaN(inX)) {
                return Limits::nan<TWorkType>;
            }

            const TWorkType y = abs(inY);
            TWorkType result;
            if (y == TWorkType(0)) {
                result = hasSignBit(inX) ? piValue : TWorkType(0);
            } else if (inX == TWorkType(0)) {
                result = piValue / TWorkType(2);
            } else if (isInfinity(y)) {
                if (isInfinity(inX)) {
                    result = inX > TWorkType(0) ? piValue / TWorkType(4) : TWorkType(3) * piValue / TWorkType(4);
                } else {
                    result = piValue / TWorkType(2);
                }
            } else if (isInfinity(inX)) {
                result = inX > TWorkType(0) ? TWorkType(0) : piValue;
            } else if (inX > TWorkType(0)) {
                result = atanPositive(y / inX);
            } else {
                result = piValue - atanPositive(y / -inX);
            }
            return hasSignBit(inY) ? -result : result;
        }

        template <Is::FloatingPoint TType>
        constexpr void checkTrigArgument(const TType inValue) {
            if (abs(inValue) > static_cast<TType>(maxTrigArgument)) {
                throw Error::Math::TrigArgumentTooLarge(inValue, maxTrigArgument);
            }
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType sin(const TType inValue) {
            if (!isReal(inValue)) {
                return Limits::nan<TType>;
            }
            // Keeps the sign of -0, which the reduction's correction terms can otherwise flip
            if (inValue == TType(0)) {
                return inValue;
            }
            checkTrigArgument(inValue);

            const auto [remainder, quadrant] = reduceHalfPi(static_cast<TWork<TType>>(inValue));
            switch (quadrant) {
                case 0: return static_cast<TType>(sinSeries(remainder));
                case 1: return static_cast<TType>(cosSeries(remainder));
                case 2: return static_cast<TType>(-sinSeries(remainder));
                default: return static_cast<TType>(-cosSeries(remainder));
            }
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType cos(const TType inValue) {
            if (!isReal(inValue)) {
                return Limits::nan<TType>;
            }
            checkTrigArgument(inValue);

            const auto [remainder, quadrant] = reduceHalfPi(static_cast<TWork<TType>>(inValue));
            switch (quadrant) {
                case 0: return static_cast<TType>(cosSeries(remainder));
                case 1: return static_cast<TType>(-sinSeries(remainder));
                case 2: return static_cast<TType>(-cosSeries(remainder));
                default: return static_cast<TType>(sinSeries(remainder));
            }
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType tan(const TType inValue) {
            if (!isReal(inValue)) {
                return Limits::nan<TType>;
            }
            if (inValue == TType(0)) {
                return inValue;
            }
            checkTrigArgument(inValue);

            const auto [remainder, quadrant] = reduceHalfPi(static_cast<TWork<TType>>(inValue));
            const auto sinValue = sinSeries(remainder);
            const auto cosValue = cosSeries(remainder);

            // Shifting by an odd multiple of pi/2 turns tan into -cot
            return static_cast<TType>(quadrant % 2 == 0 ? sinValue / cosValue : -cosValue / sinValue);
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType asin(const TType inValue) {
            if (isNaN(inValue) || abs(inValue) > TType(1)) {
                return Limits::nan<TType>;
            }
            const auto value = static_cast<TWork<TType>>(inValue);
            return static_cast<TType>(atan2Work(value, sqrt((TWork<TType>(1) - value) * (TWork<TType>(1) + value))));
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType acos(const TType inValue) {
            if (isNaN(inValue) || abs(inValue) > TType(1)) {
                return Limits::nan<TType>;
            }
            const auto value = static_cast<TWork<TType>>(inValue);
            return static_cast<TType>(atan2Work(sqrt((TWork<TType>(1) - value) * (TWork<TType>(1) + value)), value));
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType atan(const TType inValue) {
            if (isNaN(inValue)) {
                return Limits::nan<TType>;
            }
            const auto value = static_cast<TWork<TType>>(inValue);
            return static_cast<TType>(hasSignBit(value) ? -atanPositive(-value) : atanPositive(value));
        }

        template <Is::FloatingPoint TType>
        [[nodiscard]] constexpr TType atan2(const TType inY, const TType inX) {
            return static_cast<TType>(atan2Work(static_cast<TWork<TType>>(inY), static_cast<TWork<TType>>(inX)));
        }
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType sin(const TType inRadians) {
        if (!std::is_constant_evaluated()) {
            return std::sin(inRadians);
        }
        return Portable::sin(inRadians);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType cos(const TType inRadians) {
        if (!std::is_constant_evaluated()) {
            return std::cos(inRadians);
        }
        return Portable::cos(inRadians);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType tan(const TType inRadians) {
        if (!std::is_constant_evaluated()) {
            return std::tan(inRadians);
        }
        return Portable::tan(inRadians);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType asin(const TType inValue) {
        if (!std::is_constant_evaluated()) {
            return std::asin(inValue);
        }
        return Portable::asin(inValue);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType acos(const TType inValue) {
        if (!std::is_constant_evaluated()) {
            return std::acos(inValue);
        }
        return Portable::acos(inValue);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType atan(const TType inValue) {
        if (!std::is_constant_evaluated()) {
            return std::atan(inValue);
        }
        return Portable::atan(inValue);
    }

    // The angle of the point (inX, inY) from the positive x axis, in [-pi, pi]
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType atan2(const TType inY, const TType inX) {
        if (!std::is_constant_evaluated()) {
            return std::atan2(inY, inX);
        }
        return Portable::atan2(inY, inX);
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
