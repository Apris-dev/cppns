#pragma once

#include <limits>
#include <numbers>
#include <type_traits>

#include "cppns/util/traits/Traits.h"

/*
 * Properties of number types and mathematical constants in one place: std::numeric_limits and std::numbers as
 * variable templates, e.g. Limits::highest<int32>, Limits::epsilon<double>, Constants::pi<float>.
 *
 * Each value is constrained to the types it means something for. std::numeric_limits<int>::epsilon() quietly returns
 * 0, but Limits::epsilon<int32> doesn't compile.
 *
 * Limits::min and Limits::max only exist for floating point, because std::numeric_limits<T>::min() means different
 * things for integers (the most negative value) and floating point (the smallest positive normal value). Use highest
 * and lowest for the largest and most negative values of any type.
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
    template <Is::Arithmetic TType>
    inline constexpr int minExponent = std::numeric_limits<TType>::min_exponent;

    // max binary exponent
    template <Is::Arithmetic TType>
    inline constexpr int maxExponent = std::numeric_limits<TType>::max_exponent;

    // min decimal exponent
    template <Is::Arithmetic TType>
    inline constexpr int minExponent10 = std::numeric_limits<TType>::min_exponent10;

    // max decimal exponent
    template <Is::Arithmetic TType>
    inline constexpr int maxExponent10 = std::numeric_limits<TType>::max_exponent10;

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
     * Mathematical constants, each correctly rounded for TType. Multiplying or dividing by 2 is exact, so tau and halfPi
     * are too.
     *
     * float, double and types wider than long double (C++23's std::float128_t) come from std::numbers. long double comes
     * from a literal instead, because std::numbers' long double values aren't fully precise everywhere: on Intel macOS
     * they only carry double's precision. The compiler converts a long double literal with its own arbitrary precision
     * arithmetic, so it's correctly rounded for whatever format long double has (53, 64 or 113 bits). Each literal has
     * 45 significant digits, more than the 36 the widest of those needs.
     */

    namespace Internal {
        template <Is::FloatingPoint TType>
        [[nodiscard]] consteval TType choose(const long double inLongDouble, const TType inStandard) {
            if constexpr (std::is_same_v<std::remove_cv_t<TType>, long double>) {
                return inLongDouble;
            } else {
                return inStandard;
            }
        }
    }

    template <Is::FloatingPoint TType = float>
    inline constexpr TType pi = Internal::choose<TType>(3.14159265358979323846264338327950288419716940e+0L, std::numbers::pi_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType tau = TType(2) * pi<TType>;

    template <Is::FloatingPoint TType = float>
    inline constexpr TType halfPi = pi<TType> / TType(2);

    // 1 / pi
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invPi = Internal::choose<TType>(3.18309886183790671537767526745028724068919291e-1L, std::numbers::inv_pi_v<TType>);

    // 1 / sqrt(pi)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invSqrtPi = Internal::choose<TType>(5.64189583547756286948079451560772585844050629e-1L, std::numbers::inv_sqrtpi_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType e = Internal::choose<TType>(2.71828182845904523536028747135266249775724709e+0L, std::numbers::e_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType log2e = Internal::choose<TType>(1.44269504088896340735992468100189213742664595e+0L, std::numbers::log2e_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType log10e = Internal::choose<TType>(4.34294481903251827651128918916605082294397006e-1L, std::numbers::log10e_v<TType>);

    // ln(2)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType ln2 = Internal::choose<TType>(6.93147180559945309417232121458176568075500134e-1L, std::numbers::ln2_v<TType>);

    // ln(10)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType ln10 = Internal::choose<TType>(2.30258509299404568401799145468436420760110149e+0L, std::numbers::ln10_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType sqrt2 = Internal::choose<TType>(1.41421356237309504880168872420969807856967188e+0L, std::numbers::sqrt2_v<TType>);

    template <Is::FloatingPoint TType = float>
    inline constexpr TType sqrt3 = Internal::choose<TType>(1.73205080756887729352744634150587236694280525e+0L, std::numbers::sqrt3_v<TType>);

    // 1 / sqrt(3)
    template <Is::FloatingPoint TType = float>
    inline constexpr TType invSqrt3 = Internal::choose<TType>(5.77350269189625764509148780501957455647601751e-1L, std::numbers::inv_sqrt3_v<TType>);

    // The golden ratio, (1 + sqrt(5)) / 2
    template <Is::FloatingPoint TType = float>
    inline constexpr TType phi = Internal::choose<TType>(1.61803398874989484820458683436563811772030918e+0L, std::numbers::phi_v<TType>);

    // The Euler-Mascheroni constant
    template <Is::FloatingPoint TType = float>
    inline constexpr TType eulerGamma = Internal::choose<TType>(5.77215664901532860606512090082402431042159336e-1L, std::numbers::egamma_v<TType>);
}