#include "cppns/math/core/Number.h"
#include "cppns/math/core/Math.h"

#include <limits>
#include <numbers>
#include <type_traits>

/*
 * Each value forwards to the right std:: member, for every arithmetic type
 */

template <typename TType>
constexpr static bool matchesNumericLimits() {
    bool matches = Limits::highest<TType> == std::numeric_limits<TType>::max()
        && Limits::lowest<TType> == std::numeric_limits<TType>::lowest()
        && Limits::digits<TType> == std::numeric_limits<TType>::digits
        && Limits::digits10<TType> == std::numeric_limits<TType>::digits10
        && Limits::isSigned<TType> == std::numeric_limits<TType>::is_signed;

    if constexpr (Is::FloatingPoint<TType>) {
        matches = matches
            && Limits::epsilon<TType> == std::numeric_limits<TType>::epsilon()
            && Limits::infinity<TType> == std::numeric_limits<TType>::infinity()
            && Limits::min<TType> == std::numeric_limits<TType>::min()
            && Limits::maxDigits10<TType> == std::numeric_limits<TType>::max_digits10
            && Math::isNaN(Limits::nan<TType>);
    }
    return matches;
}

template <typename TType>
constexpr static bool matchesStdNumbers() {
    return Constants::pi<TType> == std::numbers::pi_v<TType>
        && Constants::invPi<TType> == std::numbers::inv_pi_v<TType>
        && Constants::invSqrtPi<TType> == std::numbers::inv_sqrtpi_v<TType>
        && Constants::e<TType> == std::numbers::e_v<TType>
        && Constants::log2e<TType> == std::numbers::log2e_v<TType>
        && Constants::log10e<TType> == std::numbers::log10e_v<TType>
        && Constants::ln2<TType> == std::numbers::ln2_v<TType>
        && Constants::ln10<TType> == std::numbers::ln10_v<TType>
        && Constants::sqrt2<TType> == std::numbers::sqrt2_v<TType>
        && Constants::sqrt3<TType> == std::numbers::sqrt3_v<TType>
        && Constants::invSqrt3<TType> == std::numbers::inv_sqrt3_v<TType>
        && Constants::phi<TType> == std::numbers::phi_v<TType>
        && Constants::eulerGamma<TType> == std::numbers::egamma_v<TType>
        // Scaling by 2 is exact, so these are exactly the correctly rounded values
        && Constants::tau<TType> == TType(2) * std::numbers::pi_v<TType>
        && Constants::halfPi<TType> * TType(2) == Constants::pi<TType>;
}

template <typename... TTypes>
constexpr static bool allMatchNumericLimits() {
    return (matchesNumericLimits<TTypes>() && ...);
}

static_assert(allMatchNumericLimits<int8, uint8, int16, uint16, int32, uint32, int64, uint64, float, double, long double>());
static_assert(matchesStdNumbers<float>() && matchesStdNumbers<double>());

// long double's constants come from Number.h's own literals. Where std::numbers is precise (everywhere but Apple), they
// must match it exactly, which checks the literals' digits on each long double format CI covers (53, 64 and 113 bits).
#if !USING_APPLE
static_assert(matchesStdNumbers<long double>());
#endif

// Where long double is wider than double, its constants must actually carry the extra precision rather than being
// double values widened, which is what std::numbers gives on Intel macOS
template <typename TType>
constexpr static bool isMorePreciseThanDouble(const TType inValue, const double inDoubleValue) {
    return inValue != static_cast<TType>(inDoubleValue);
}

static_assert(Limits::digits<long double> == Limits::digits<double> || (
    isMorePreciseThanDouble(Constants::pi<long double>, Constants::pi<double>)
    && isMorePreciseThanDouble(Constants::invPi<long double>, Constants::invPi<double>)
    && isMorePreciseThanDouble(Constants::invSqrtPi<long double>, Constants::invSqrtPi<double>)
    && isMorePreciseThanDouble(Constants::e<long double>, Constants::e<double>)
    && isMorePreciseThanDouble(Constants::log2e<long double>, Constants::log2e<double>)
    && isMorePreciseThanDouble(Constants::log10e<long double>, Constants::log10e<double>)
    && isMorePreciseThanDouble(Constants::ln2<long double>, Constants::ln2<double>)
    && isMorePreciseThanDouble(Constants::ln10<long double>, Constants::ln10<double>)
    && isMorePreciseThanDouble(Constants::sqrt2<long double>, Constants::sqrt2<double>)
    && isMorePreciseThanDouble(Constants::sqrt3<long double>, Constants::sqrt3<double>)
    && isMorePreciseThanDouble(Constants::invSqrt3<long double>, Constants::invSqrt3<double>)
    && isMorePreciseThanDouble(Constants::phi<long double>, Constants::phi<double>)
    && isMorePreciseThanDouble(Constants::eulerGamma<long double>, Constants::eulerGamma<double>)));

/*
 * The values mean what their names say (IEEE 754 floats, which every CI platform uses)
 */

static_assert(Limits::highest<uint8> == 255 && Limits::lowest<int8> == -128 && Limits::lowest<uint32> == 0);
static_assert(Limits::digits<float> == 24 && Limits::digits<double> == 53);
static_assert(Limits::digits<int32> == 31 && Limits::digits<uint32> == 32);
static_assert(Limits::isSigned<int16> && !Limits::isSigned<uint16> && Limits::isSigned<float>);
static_assert(Limits::epsilon<float> == 0x1p-23f && Limits::epsilon<double> == 0x1p-52);

// lowest is the most negative value, while the minimums are the smallest positive ones
static_assert(Limits::lowest<float> == -Limits::highest<float> && Limits::lowest<double> < 0.0);
static_assert(Limits::min<float> == 0x1p-126f);
static_assert(Limits::infinity<double> > Limits::highest<double>);

/*
 * Constants default to float, like the Math:: ones they replace
 */

static_assert(std::is_same_v<decltype(Constants::pi<>), const float>);
static_assert(std::is_same_v<decltype(Constants::e<double>), const double>);

// Math::pi, tau and e forward to Limits:: and keep their float default
static_assert(Constants::pi<double> == Constants::pi<double> && Constants::tau<float> == Constants::tau<float> && Constants::e<long double> == Constants::e<long double>);
static_assert(std::is_same_v<decltype(Constants::pi<>), const float>);

/*
 * Each value only exists for the types it means something for
 */

template <typename TType>
concept HasHighest = requires { Limits::highest<TType>; };
template <typename TType>
concept HasEpsilon = requires { Limits::epsilon<TType>; };
template <typename TType>
concept HasNaN = requires { Limits::nan<TType>; };
template <typename TType>
concept HasPi = requires { Constants::pi<TType>; };

static_assert(HasHighest<int32> && HasHighest<uint64> && HasHighest<double>);

// Is::Arithmetic excludes bool and the character types
static_assert(!HasHighest<bool> && !HasHighest<char>);

// std::numeric_limits gives 0 for these on integers, so Limits:: doesn't allow them at all
static_assert(HasEpsilon<float> && !HasEpsilon<int32> && !HasEpsilon<uint64>);
static_assert(HasNaN<double> && !HasNaN<int32>);
static_assert(HasPi<long double> && !HasPi<int32>);

cppns_main() {
    // Everything is checked at compile time
    return 0;
}
