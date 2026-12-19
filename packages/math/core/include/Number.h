#pragma once

#include <limits>
#include <numbers>

#include "cppns/util/traits/Traits.h"

/*
 * Properties of number types and mathematical constants in one place: std::numeric_limits and std::numbers as
 * variable templates, e.g. Constant::max<int32>, Constant::epsilon<double>, Constant::pi<float>.
 *
 * Each value is constrained to the types it means something for. std::numeric_limits<int>::epsilon() quietly returns
 * 0, but Limits::epsilon<int32> doesn't compile.
 *
 * There's deliberately no Limits::min. std::numeric_limits<float>::min() is the smallest positive normal value rather
 * than the most negative one, which is a well known trap. Use lowest for the most negative value of any type, or
 * minNormal / minSubnormal for the smallest positive floating point values.
 */

namespace Limits {

    /*
     * Limits, for any Is::Arithmetic type
     */

    // The largest finite value
    template <Is::Arithmetic TType>
    inline constexpr TType highest = std::numeric_limits<TType>::max();

    // The most negative finite value (0 for unsigned types)
    template <Is::Arithmetic TType>
    inline constexpr TType lowest = std::numeric_limits<TType>::lowest();

    // The smallest positive value
    template <Is::FloatingPoint TType>
    inline constexpr TType min = std::numeric_limits<TType>::min();

    // The largest positive value
    template <Is::FloatingPoint TType>
    inline constexpr TType max = std::numeric_limits<TType>::max();

    // min binary exponent
    template <Is::FloatingPoint TType>
    inline constexpr TType minExponent = std::numeric_limits<TType>::min_exponent();

    // max binary exponent
    template <Is::FloatingPoint TType>
    inline constexpr TType maxExponent = std::numeric_limits<TType>::max_exponent();

    // min decimal exponent
    template <Is::FloatingPoint TType>
    inline constexpr TType minExponent10 = std::numeric_limits<TType>::min_exponent10();

    // max decimal exponent
    template <Is::FloatingPoint TType>
    inline constexpr TType maxExponent10 = std::numeric_limits<TType>::max_exponent10();

    // The number of bits in the value: the significand's bits for floating point (including the implicit one), and
    // the non-sign bits for integers. long double's varies between platforms: 53, 64 or 113.
    template <Is::Arithmetic TType>
    inline constexpr int digits = std::numeric_limits<TType>::digits;

    // How many decimal digits always survive a round trip through TType
    template <Is::Arithmetic TType>
    inline constexpr int digits10 = std::numeric_limits<TType>::digits10;

    template <Is::Arithmetic TType>
    inline constexpr bool isSigned = std::numeric_limits<TType>::is_signed;

    /*
     * Limits, for floating point only
     */

    // The gap between 1 and the next representable value
    template <Is::FloatingPoint TType>
    inline constexpr TType epsilon = std::numeric_limits<TType>::epsilon();

    template <Is::FloatingPoint TType>
    inline constexpr TType infinity = std::numeric_limits<TType>::infinity();

    // A quiet NaN. NaN never equals anything, itself included, so check for it with Math::isNaN rather than ==.
    template <Is::FloatingPoint TType>
    inline constexpr TType nan = std::numeric_limits<TType>::quiet_NaN();

    // How many decimal digits printing needs so that parsing gives back exactly the same value
    template <Is::FloatingPoint TType>
    inline constexpr int maxDigits10 = std::numeric_limits<TType>::max_digits10;
}

namespace Constants {
    /*
     * Constants, forwarded to std::numbers so each is correctly rounded for TType (including long double, whose
     * precision varies between platforms). Multiplying or dividing by 2 is exact, so tau and halfPi are too.
     */

    template <Is::FloatingPoint TType = float>
    inline constexpr TType pi = std::numbers::pi_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType tau = TType(2) * std::numbers::pi_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType halfPi = std::numbers::pi_v<TType> / TType(2);

    // 1 / pi
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invPi = std::numbers::inv_pi_v<TType>;

    // 1 / sqrt(pi)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invSqrtPi = std::numbers::inv_sqrtpi_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType e = std::numbers::e_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType log2e = std::numbers::log2e_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType log10e = std::numbers::log10e_v<TType>;

    // ln(2)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType ln2 = std::numbers::ln2_v<TType>;

    // ln(10)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType ln10 = std::numbers::ln10_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType sqrt2 = std::numbers::sqrt2_v<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType sqrt3 = std::numbers::sqrt3_v<TType>;

    // 1 / sqrt(3)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invSqrt3 = std::numbers::inv_sqrt3_v<TType>;

    // The golden ratio, (1 + sqrt(5)) / 2
    template <Is::FloatingPoint TType = float>
    inline constexpr TType phi = std::numbers::phi_v<TType>;

    // The Euler-Mascheroni constant
    template <Is::FloatingPoint TType = float>
    inline constexpr TType eulerGamma = std::numbers::egamma_v<TType>;
}