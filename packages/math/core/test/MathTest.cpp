#include "cppns/math/core/Math.h"
#include "cppns/io/core/Printer.h"

// Everything in Math that can be constexpr should be tested here

// Everything in Math.h must work at compile time
static_assert(Math::abs(-3) == 3);
static_assert(Math::abs(2.5) == 2.5);
static_assert(Math::abs(7u) == 7u);
static_assert(Math::sign(-4.0) == -1.0 && Math::sign(0) == 0 && Math::sign(9) == 1 && Math::sign(0u) == 0u);
static_assert(Math::min(2, 5) == 2 && Math::max(2, 5) == 5);
static_assert(Math::clamp(12, 0, 10) == 10 && Math::clamp(-1, 0, 10) == 0 && Math::clamp(5, 0, 10) == 5);
static_assert(Math::square(-3) == 9);
static_assert(Math::lerp(2.0, 6.0, 0.0) == 2.0 && Math::lerp(2.0, 6.0, 1.0) == 6.0 && Math::lerp(2.0, 6.0, 0.5) == 4.0);
static_assert(Math::sqrt(16.0) == 4.0 && Math::sqrt(0.25f) == 0.5f && Math::sqrt(0.0) == 0.0);

// Lossless conversions: anything the target holds exactly. Narrowing, truncating and sign changes are not.
static_assert(Math::LosslessConvertible<float, float> && Math::LosslessConvertible<int32, int32>);
static_assert(Math::LosslessConvertible<float, double> && Math::LosslessConvertible<int8, int32> && Math::LosslessConvertible<uint8, int16>);
static_assert(Math::LosslessConvertible<int32, double> && Math::LosslessConvertible<int16, float> && Math::LosslessConvertible<uint32, int64>);
static_assert(!Math::LosslessConvertible<double, float> && !Math::LosslessConvertible<int64, int32>);
static_assert(!Math::LosslessConvertible<float, int32> && !Math::LosslessConvertible<double, int64>);
static_assert(!Math::LosslessConvertible<int32, float> && !Math::LosslessConvertible<int64, double>);
static_assert(!Math::LosslessConvertible<int32, uint32> && !Math::LosslessConvertible<int8, uint64> && !Math::LosslessConvertible<uint32, int32>);

static_assert(Math::isNearlyEqual(Math::sqrt(2.0), 1.4142135623730951));
static_assert(Math::isNearlyEqual(Math::sqrt(1e300), 1e150));

// Scaled back to around 1, since near zero isNearlyEqual is absolute and any tiny result would pass
static_assert(Math::isNearlyEqual(Math::sqrt(1e-300) * 1e150, 1.0));

// The constexpr sqrt must stay accurate across the whole exponent range of each type, which for 80/128-bit
// long double (GCC/Clang on x86 and Linux arm64) is far wider than double's
template <typename TType>
constexpr static bool isSqrtAccurateAtExtremes() {
    constexpr TType largest = std::numeric_limits<TType>::max();
    constexpr TType smallest = std::numeric_limits<TType>::min();
    constexpr TType largestRoot = Math::sqrt(largest);
    constexpr TType smallestRoot = Math::sqrt(smallest);
    // (root / x) * root == 1 without ever squaring past the representable range
    return Math::isNearlyEqual((largestRoot / largest) * largestRoot, TType(1))
        && Math::isNearlyEqual((smallestRoot / smallest) * smallestRoot, TType(1));
}
static_assert(isSqrtAccurateAtExtremes<float>());
static_assert(isSqrtAccurateAtExtremes<double>());
static_assert(isSqrtAccurateAtExtremes<long double>());

// Infinity and NaN are never nearly equal to a finite value
static_assert(Math::isNearlyEqual(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()));
static_assert(!Math::isNearlyEqual(std::numeric_limits<double>::infinity(), 1.0));
static_assert(!Math::isNearlyEqual(-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()));
static_assert(!Math::isNearlyEqual(std::numeric_limits<double>::quiet_NaN(), 1.0));

// Plain char's signedness is platform dependent, so character types are not Arithmetic; int8/uint8 are
static_assert(!Is::Arithmetic<char> && !Is::Arithmetic<char32> && !Is::Arithmetic<bool>);
static_assert(Is::Arithmetic<int8> && Is::Arithmetic<uint8> && Is::Arithmetic<float>);
static_assert(Math::isNearlyEqual(Math::degrees(Math::pi<double>), 180.0));
static_assert(Math::isNearlyEqual(Math::radians(90.0f), Math::pi<float> / 2.0f));
static_assert(Math::isNearlyEqual(Math::tau<double>, 2.0 * Math::pi<double>));
static_assert(!Math::isNearlyEqual(1.0, 1.001));
static_assert(Math::isNearlyZero(1e-12) && !Math::isNearlyZero(1e-3));

cppns_main() {

    // Since sqrt uses different methods depending on if it is constexpr, both methods should agree
    {
        volatile double input = 2.0;
        constexpr double compileTime = Math::sqrt(2.0);
        Assert::True(Math::isNearlyEqual(Math::sqrt(input), compileTime), "Runtime and constexpr sqrt should agree");
    }

    // Invalid sqrt inputs produce NaN at runtime and compile time
    {
        constexpr double compileTime = Math::sqrt(-1.0);
        volatile double input = -1.0;
        const double runtime = Math::sqrt(input);
        Assert::True(compileTime != compileTime, "constexpr sqrt of a negative should be NaN");
        Assert::True(runtime != runtime, "Runtime sqrt of a negative should be NaN");
    }

    // isNearlyEqual is relative for large values, so a tiny relative error passes
    {
        Assert::True(Math::isNearlyEqual(1e10, 1e10 + 1.0), "A relative error of 1e-10 should be nearly equal");
        Assert::False(Math::isNearlyEqual(1e10, 1.001e10), "A relative error of 1e-3 should not be nearly equal");
    }

    return 0;
}
