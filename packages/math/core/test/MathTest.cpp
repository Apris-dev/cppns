#include "cppns/math/core/Math.h"
#include "cppns/io/core/Printer.h"

// C++23's std::float128_t is wider than long double on most platforms, so it takes a different path in the
// compile-time trig. Checked where its std:: functions are known to be accurate: glibc on x64 and arm64 Linux.
#if USING_CXX23 && USING_LINUX && (USING_X64 || USING_ARM64) && defined(__STDCPP_FLOAT128_T__)
    #include <stdfloat>
    #define CPPNS_TEST_FLOAT128 1
#else
    #define CPPNS_TEST_FLOAT128 0
#endif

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
    constexpr TType largest = Limits::max<TType>;
    constexpr TType smallest = Limits::min<TType>;
    constexpr TType largestRoot = Math::sqrt(largest);
    constexpr TType smallestRoot = Math::sqrt(smallest);
    // (root / x) * root == 1 without ever squaring past the representable range
    return Math::isNearlyEqual((largestRoot / largest) * largestRoot, TType(1))
        && Math::isNearlyEqual((smallestRoot / smallest) * smallestRoot, TType(1));
}
static_assert(isSqrtAccurateAtExtremes<float>());
static_assert(isSqrtAccurateAtExtremes<double>());
static_assert(isSqrtAccurateAtExtremes<long double>());

// Trigonometry. Everything here is constant evaluated, so it runs the Math::Portable implementations.
template <typename TType>
constexpr static bool areTrigValuesCorrect() {
    constexpr TType piValue = Constants::pi<TType>;
    return Math::sin(TType(0)) == TType(0) && Math::cos(TType(0)) == TType(1)
        && Math::isNearlyEqual(Math::sin(piValue / 6), TType(0.5))
        && Math::isNearlyEqual(Math::cos(piValue / 3), TType(0.5))
        && Math::isNearlyEqual(Math::sin(piValue / 2), TType(1))
        && Math::isNearlyEqual(Math::sin(-piValue / 2), TType(-1))
        && Math::isNearlyEqual(Math::cos(piValue), TType(-1))
        && Math::isNearlyZero(Math::sin(piValue))
        && Math::isNearlyEqual(Math::tan(piValue / 4), TType(1))
        && Math::isNearlyEqual(Math::tan(-piValue / 3), -Math::sqrt(TType(3)))
        && Math::isNearlyEqual(Math::asin(TType(1)), piValue / 2)
        && Math::isNearlyEqual(Math::asin(TType(-0.5)), -piValue / 6)
        && Math::acos(TType(1)) == TType(0)
        && Math::isNearlyEqual(Math::acos(TType(-1)), piValue)
        && Math::isNearlyEqual(Math::acos(TType(0.5)), piValue / 3)
        && Math::isNearlyEqual(Math::atan(TType(1)), piValue / 4)
        && Math::isNearlyEqual(Math::atan(TType(-1e30)), -piValue / 2)
        && Math::isNearlyEqual(Math::atan2(TType(1), TType(-1)), TType(3) * piValue / 4)
        && Math::isNearlyEqual(Math::atan2(TType(-2), TType(-2)), TType(-3) * piValue / 4)
        && Math::isNearlyEqual(Math::atan2(TType(3), TType(0)), piValue / 2);
}
static_assert(areTrigValuesCorrect<float>());
static_assert(areTrigValuesCorrect<double>());
static_assert(areTrigValuesCorrect<long double>());

template <typename TType>
constexpr static bool areTrigIdentitiesHeld() {
    for (int i = -20; i <= 20; ++i) {
        const TType angle = TType(i) * TType(0.73);
        const TType sinValue = Math::sin(angle);
        const TType cosValue = Math::cos(angle);

        // sin is odd and cos is even, exactly, because the range reduction is symmetric
        if (Math::sin(-angle) != -sinValue || Math::cos(-angle) != cosValue) {
            return false;
        }
        if (!Math::isNearlyEqual(sinValue * sinValue + cosValue * cosValue, TType(1))) {
            return false;
        }

        // atan2 recovers the angle, wrapped into [-pi, pi]
        TType wrapped = angle;
        while (wrapped > Constants::pi<TType>) {
            wrapped -= Constants::tau<TType>;
        }
        while (wrapped < -Constants::pi<TType>) {
            wrapped += Constants::tau<TType>;
        }
        if (!Math::isNearlyEqual(Math::atan2(sinValue, cosValue), wrapped)) {
            return false;
        }
    }
    return true;
}
static_assert(areTrigIdentitiesHeld<float>());
static_assert(areTrigIdentitiesHeld<double>());
static_assert(areTrigIdentitiesHeld<long double>());

// Signed zeros and special values match std::
static_assert(std::bit_cast<uint64>(Math::sin(-0.0)) == std::bit_cast<uint64>(-0.0));
static_assert(std::bit_cast<uint64>(Math::tan(-0.0)) == std::bit_cast<uint64>(-0.0));
static_assert(std::bit_cast<uint64>(Math::asin(-0.0)) == std::bit_cast<uint64>(-0.0));
static_assert(std::bit_cast<uint64>(Math::atan(-0.0)) == std::bit_cast<uint64>(-0.0));
static_assert(std::bit_cast<uint64>(Math::atan2(-0.0, 1.0)) == std::bit_cast<uint64>(-0.0));
static_assert(Math::atan2(0.0, 0.0) == 0.0);
static_assert(Math::atan2(0.0, -0.0) == Constants::pi<double> && Math::atan2(-0.0, -1.0) == -Constants::pi<double>);
static_assert(Math::isNearlyEqual(Math::atan(Limits::infinity<double>), Constants::pi<double> / 2));
static_assert(Math::isNearlyEqual(Math::atan2(Limits::infinity<double>, -Limits::infinity<double>), 3 * Constants::pi<double> / 4));
static_assert(Math::isNearlyEqual(Math::atan2(-1.0, -Limits::infinity<double>), -Constants::pi<double>));
static_assert(Math::isNaN(Math::sin(Limits::infinity<double>)));
static_assert(Math::isNaN(Math::cos(Limits::nan<float>)));
static_assert(Math::isNaN(Math::asin(1.5)) && Math::isNaN(Math::acos(-1.0001f)));
static_assert(Math::isNaN(Math::atan2(Limits::nan<double>, 1.0)));

// Infinity and NaN are never nearly equal to a finite value
static_assert(Math::isNearlyEqual(Limits::infinity<double>, Limits::infinity<double>));
static_assert(!Math::isNearlyEqual(Limits::infinity<double>, 1.0));
static_assert(!Math::isNearlyEqual(-Limits::infinity<double>, Limits::infinity<double>));
static_assert(!Math::isNearlyEqual(Limits::nan<double>, 1.0));

// Plain char's signedness is platform dependent, so character types are not Arithmetic; int8/uint8 are
static_assert(!Is::Arithmetic<char> && !Is::Arithmetic<char32> && !Is::Arithmetic<bool>);
static_assert(Is::Arithmetic<int8> && Is::Arithmetic<uint8> && Is::Arithmetic<float>);
static_assert(Math::isNearlyEqual(Math::degrees(Constants::pi<double>), 180.0));
static_assert(Math::isNearlyEqual(Math::radians(90.0f), Constants::pi<float> / 2.0f));
static_assert(Math::isNearlyEqual(Constants::tau<double>, 2.0 * Constants::pi<double>));
static_assert(!Math::isNearlyEqual(1.0, 1.001));
static_assert(Math::isNearlyZero(1e-12) && !Math::isNearlyZero(1e-3));

// The difference between two results in units of TType's epsilon, relative to the expected result (absolute below 1)
template <typename TType>
static double getErrorInEpsilons(const TType inActual, const TType inExpected) {
    // Calculated in long double, or TType if that's wider
    using TWide = std::conditional_t<(Limits::digits<TType> > Limits::digits<long double>), TType, long double>;
    const TWide difference = Math::abs(static_cast<TWide>(inActual) - static_cast<TWide>(inExpected));
    const TWide scale = Math::max(TWide(1), Math::abs(static_cast<TWide>(inExpected)));
    return static_cast<double>(difference / (scale * static_cast<TWide>(Limits::epsilon<TType>)));
}

// std:: is only a useful reference where it's more accurate than the code it checks. Some platforms implement long
// double trig with x87 instructions instead: MinGW, and 32-bit x86, whose fsin QEMU (used by CI) only emulates in
// double precision. So long double is compared on Linux x64 and arm64 (whose glibc is accurate), and wherever long
// double is just double.
constexpr bool isLongDoubleStdAccurate = sizeof(long double) == sizeof(double) || (USING_LINUX && (USING_X64 || USING_ARM64));

// MinGW's runtime may use x87 instructions for sin/cos too, which lose accuracy for large angles
constexpr bool isLargeAngleStdAccurate = !USING_MINGW;

// 32-bit x86 MSVC calls the x87 instructions for double sin/cos/tan. Their argument reduction only knows pi to 66
// bits: against an accurate reference they are off by ~24 epsilon (sin/cos at 4e6 rad) and ~100 (tan at 1e3 rad).
constexpr bool isStdTrigAccurate = !(USING_MSVC && USING_X86);

// Runs the compile-time implementations at runtime and compares them to std:: across each function's range. With a
// wider type to work in, the result is rounded once and lands within about an epsilon. Without one (long double, and
// double where long double is the same size, like MSVC), rounding builds up inside the series to a few epsilon.
template <typename TType>
static void checkPortableTrigAgainstStd(const char* inTypeName) {
    constexpr bool hasWiderWorkType = Limits::digits<Math::Portable::TWork<TType>> > Limits::digits<TType>;
    constexpr double allowedError = hasWiderWorkType ? 2.0 : 8.0;

    double sinError = 0.0;
    double cosError = 0.0;
    double tanError = 0.0;
    double asinError = 0.0;
    double acosError = 0.0;
    double atanError = 0.0;
    double atan2Error = 0.0;

    const auto checkAngle = [&](const TType inAngle) {
        if constexpr (isStdTrigAccurate) {
            sinError = Math::max(sinError, getErrorInEpsilons(Math::Portable::sin(inAngle), std::sin(inAngle)));
            cosError = Math::max(cosError, getErrorInEpsilons(Math::Portable::cos(inAngle), std::cos(inAngle)));
            tanError = Math::max(tanError, getErrorInEpsilons(Math::Portable::tan(inAngle), std::tan(inAngle)));
        }
    };

    for (int i = -20000; i <= 20000; ++i) {
        // About [-1034, 1034] radians
        checkAngle(static_cast<TType>(i) * TType(0.0517));

        // [-1, 1]
        const TType unit = static_cast<TType>(i) / TType(20000);
        asinError = Math::max(asinError, getErrorInEpsilons(Math::Portable::asin(unit), std::asin(unit)));
        acosError = Math::max(acosError, getErrorInEpsilons(Math::Portable::acos(unit), std::acos(unit)));

        // Up to about 1e9 in magnitude, to reach every branch of the reduction
        const TType wide = static_cast<TType>(i) * static_cast<TType>(i) * static_cast<TType>(i) / TType(8000);
        atanError = Math::max(atanError, getErrorInEpsilons(Math::Portable::atan(wide), std::atan(wide)));

        // A grid over every quadrant, including both axes
        const TType y = static_cast<TType>(i % 201 - 100) * TType(0.37);
        const TType x = static_cast<TType>(i / 201) * TType(0.41);
        atan2Error = Math::max(atan2Error, getErrorInEpsilons(Math::Portable::atan2(y, x), std::atan2(y, x)));
    }

    // Large angles, up to the compile-time limit of 2^22
    if constexpr (isLargeAngleStdAccurate) {
        for (int i = 1; i <= 2000; ++i) {
            const TType angle = static_cast<TType>(i) * TType(2097.15);
            checkAngle(angle);
            checkAngle(-angle);
        }
    }

    print << inTypeName << " compile-time trig vs std::, worst error in epsilons: sin " << sinError << ", cos " << cosError
        << ", tan " << tanError << ", asin " << asinError << ", acos " << acosError << ", atan " << atanError
        << ", atan2 " << atan2Error << EOL;

    const double worst = Math::max(Math::max(Math::max(sinError, cosError), Math::max(tanError, asinError)),
                                   Math::max(Math::max(acosError, atanError), atan2Error));
    Assert::True(worst <= allowedError, "Compile-time trig should match std:: to within a few epsilon");
}

cppns_main() {

    // The compile-time trig implementations must agree with the runtime std:: ones
    checkPortableTrigAgainstStd<float>("float");
    checkPortableTrigAgainstStd<double>("double");
    if constexpr (isLongDoubleStdAccurate) {
        checkPortableTrigAgainstStd<long double>("long double");
    } else {
        print << "long double compile-time trig not compared: std:: long double trig is less accurate on this platform" << EOL;
    }
#if CPPNS_TEST_FLOAT128
    checkPortableTrigAgainstStd<std::float128_t>("float128_t");
#endif
    // Compile-time sin/cos/tan reject angles they can't reduce accurately, instead of returning a wrong value
    {
        bool threw = false;
        try {
            [[maybe_unused]] const double value = Math::Portable::sin(1e7);
        } catch (const Error::Math::TrigArgumentTooLarge&) {
            threw = true;
        }
        Assert::True(threw, "Compile-time sin of 1e7 should throw TrigArgumentTooLarge");
    }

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
        Assert::True(Math::isNaN(compileTime), "constexpr sqrt of a negative should be NaN");
        Assert::True(Math::isNaN(runtime), "Runtime sqrt of a negative should be NaN");
    }

    // isNearlyEqual is relative for large values, so a tiny relative error passes
    {
        Assert::True(Math::isNearlyEqual(1e10, 1e10 + 1.0), "A relative error of 1e-10 should be nearly equal");
        Assert::False(Math::isNearlyEqual(1e10, 1.001e10), "A relative error of 1e-3 should not be nearly equal");
    }

    return 0;
}
