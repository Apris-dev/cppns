#include "cppns/math/core/Vec.h"

#include <type_traits>

// Layout and type properties that matter for passing vectors around and to graphics APIs
static_assert(sizeof(TVec3) == 3 * sizeof(float));
static_assert(sizeof(TVec<8, double>) == 8 * sizeof(double));
static_assert(std::is_trivially_copyable_v<TVec4>);
static_assert(std::is_standard_layout_v<TVec4>);
static_assert(TVec4::getSize() == 4);

// Construction
static_assert(TVec3() == TVec3(0.0f));
static_assert(TVec3(2.0f) == TVec3{2, 2, 2});
static_assert(TVec4(TVec3{1, 2, 3}, 4) == TVec4{1, 2, 3, 4});
static_assert(TVec4(TVec2{1, 2}, 3, 4) == TVec4{1, 2, 3, 4});
static_assert(TVec2(TVec4{1, 2, 3, 4}) == TVec2{1, 2});
static_assert(TVec2i(TVec2{1.9f, -2.9f}) == TVec2i{1, -2});
static_assert(std::is_same_v<decltype(TVec{1.0, 2.0, 3.0}), TVec3d>);
static_assert(std::is_same_v<decltype(TVec{1, 2}), TVec2i>);

// Implicit conversion from a scalar would make 'vec == 0' and similar silently compile
static_assert(!std::is_convertible_v<float, TVec3>);

// Only a same size vector with components that widen without loss converts implicitly
static_assert(std::is_convertible_v<TVec3, TVec3d>);
static_assert(std::is_convertible_v<TVec3i, TVec3d>);
static_assert(!std::is_convertible_v<TVec3d, TVec3>);
static_assert(!std::is_convertible_v<TVec3, TVec3i>);
static_assert(!std::is_convertible_v<TVec3i, TVec3u>);
static_assert(!std::is_convertible_v<TVec4, TVec3>);    // dropping a component is never implicit
static_assert(!std::is_convertible_v<TVec4, TVec3d>);
static_assert(!std::is_convertible_v<TVec2, TVec3>);    // and neither is inventing one
static_assert(std::is_constructible_v<TVec3, TVec3d> && std::is_constructible_v<TVec3, TVec4>);

// Mixed precision arithmetic promotes to the wider type, since the narrower vector converts implicitly
static_assert(std::is_same_v<decltype(TVec3{} + TVec3d{}), TVec3d>);
static_assert(TVec3{1, 2, 3} + TVec3d{4, 5, 6} == TVec3d{5, 7, 9});

// Named components and indexing refer to the same values
static_assert([] {
    TVec4 vec{1, 2, 3, 4};
    vec[2] = 10;
    vec.w = 20;
    return vec.z == 10 && vec[3] == 20 && vec.x == 1 && vec[1] == 2;
}());

static_assert([] {
    TVec<6, int32> vec;
    for (size_t i = 0; i < vec.getSize(); ++i) {
        vec[i] = static_cast<int32>(i * i);
    }
    return vec[5] == 25 && Math::dot(vec, TVec<6, int32>(1)) == 55;
}());

// Arithmetic
static_assert(TVec3{1, 2, 3} + TVec3{4, 5, 6} == TVec3{5, 7, 9});
static_assert(TVec3{4, 5, 6} - TVec3{1, 2, 3} == TVec3(3.0f));
static_assert(TVec3{1, 2, 3} * TVec3{2, 2, 2} == TVec3{2, 4, 6});
static_assert(TVec3{2, 4, 6} / 2 == TVec3{1, 2, 3});
static_assert(2 * TVec3{1, 2, 3} == TVec3{1, 2, 3} * 2);
static_assert(12 / TVec3{1, 2, 3} == TVec3{12, 6, 4});
static_assert(-TVec2{1, -2} == TVec2{-1, 2});
static_assert(TVec2u{3, 4} + 1u == TVec2u{4, 5});
static_assert(TVec2{1, 2} != TVec2{1, 3});

// Geometric
static_assert(Math::dot(TVec3{1, 2, 3}, TVec3{4, 5, 6}) == 32);
static_assert(Math::cross(TVec3{1, 0, 0}, TVec3{0, 1, 0}) == TVec3{0, 0, 1});
static_assert(Math::cross(TVec3i{0, 1, 0}, TVec3i{1, 0, 0}) == TVec3i{0, 0, -1});
static_assert(Math::lengthSquared(TVec2i{3, 4}) == 25);
static_assert(Math::length(TVec2{3, 4}) == 5);
static_assert(Math::distance(TVec3{1, 1, 1}, TVec3{1, 4, 5}) == 5);
static_assert(Math::isNearlyEqual(Math::normalize(TVec3{0, 3, 4}), TVec3{0, 0.6f, 0.8f}));
static_assert(Math::isNormalized(Math::normalize(TVec4d{1, -2, 3, -4})));
static_assert(Math::normalize(TVec3()) == TVec3());

// Components whose squares would overflow or underflow still give the right length and direction
static_assert(Math::isNearlyEqual(Math::length(TVec3d{3e200, 4e200, 0}), 5e200));
static_assert(Math::isNearlyEqual(Math::length(TVec3{3e30f, 4e30f, 0}), 5e30f));
static_assert(Math::isNormalized(Math::normalize(TVec2d{1e300, 1e300})));
static_assert(Math::isNearlyEqual(Math::length(TVec2d{3e-200, 4e-200}) / 5e-200, 1.0));
static_assert(Math::isNormalized(Math::normalize(TVec3d{1e-300, 0, 0})));
static_assert(Math::isNaN(Math::length(TVec2{Limits::nan<float>, 0})));
static_assert(Math::length(TVec2{Limits::infinity<float>, 1}) == Limits::infinity<float>);
static_assert(Math::reflect(TVec2{1, -1}, TVec2{0, 1}) == TVec2{1, 1});

// Component-wise
static_assert(Math::abs(TVec3i{-1, 2, -3}) == TVec3i{1, 2, 3});
static_assert(Math::min(TVec2{1, 5}, TVec2{3, 2}) == TVec2{1, 2});
static_assert(Math::max(TVec2{1, 5}, TVec2{3, 2}) == TVec2{3, 5});
static_assert(Math::clamp(TVec3{-1, 0.5f, 2}, 0.0f, 1.0f) == TVec3{0, 0.5f, 1});
static_assert(Math::lerp(TVec2{0, 10}, TVec2{10, 20}, 0.5f) == TVec2{5, 15});

// Swizzling
static_assert(TVec3{1, 2, 3}.swizzle<2, 1, 0>() == TVec3{3, 2, 1});
static_assert(TVec3{1, 2, 3}.swizzle<"zyx">() == TVec3{3, 2, 1});
static_assert(TVec4{1, 2, 3, 4}.swizzle<"xy">() == TVec2{1, 2});
static_assert(TVec4{1, 2, 3, 4}.swizzle<"uv">() == TVec2{1, 2});
static_assert(TVec4{1, 2, 3, 4}.swizzle<"vu">() == TVec2{2, 1});
static_assert(TVec4{1, 2, 3, 4}.swizzle<"bgra">() == TVec4{3, 2, 1, 4});
static_assert(TVec4{1, 2, 3, 4}.swizzle<"xgbw">() == TVec4{1, 2, 3, 4});
static_assert(TVec2{1, 2}.swizzle<"xxyy">() == TVec4{1, 1, 2, 2});
static_assert(TVec<1, float>{5}.swizzle<"xx">() == TVec2{5, 5});
static_assert(TVec3i{1, 2, 3}.swizzle<"yz">() == TVec2i{2, 3});
static_assert(std::is_same_v<decltype(TVec3d{}.swizzle<"zyxx">()), TVec4d>);
static_assert(std::is_same_v<decltype(TVec3d{}.swizzle<0, 1>()), TVec2d>);

// Masks that can't produce a vector are rejected at compile time
template <typename TVecType>
concept CanSwizzleXYZ = requires(TVecType inVec) { inVec.template swizzle<"xyz">(); };
template <typename TVecType>
concept CanSwizzleIndex2 = requires(TVecType inVec) { inVec.template swizzle<0, 2>(); };
template <typename TVecType>
concept CanSwizzleX = requires(TVecType inVec) { inVec.template swizzle<"x">(); };
template <typename TVecType>
concept CanSwizzleXQ = requires(TVecType inVec) { inVec.template swizzle<"xq">(); };
template <typename TVecType>
concept CanSwizzleEmpty = requires(TVecType inVec) { inVec.template swizzle<>(); };

// z doesn't exist in a TVec2
static_assert(CanSwizzleXYZ<TVec3> && !CanSwizzleXYZ<TVec2>);
static_assert(CanSwizzleIndex2<TVec3> && !CanSwizzleIndex2<TVec2>);
// a single component is just vec.x
static_assert(!CanSwizzleX<TVec4>);
// q isn't a swizzle letter
static_assert(!CanSwizzleXQ<TVec4>);
static_assert(!CanSwizzleEmpty<TVec4>);

cppns_main() {

    // Out of range indexing throws instead of reading a neighbouring component
    {
        TVec3 vec{1, 2, 3};
        bool threw = false;
        try {
            [[maybe_unused]] const float value = vec[3];
        } catch (const Error::Math::IndexOutOfRange&) {
            threw = true;
        }
        Assert::True(threw, "Indexing past the end of a TVec3 should throw IndexOutOfRange");
    }

    {
        const TVec<5, float> vec;
        bool threw = false;
        try {
            [[maybe_unused]] const float value = vec[5];
        } catch (const Error::Math::IndexOutOfRange&) {
            threw = true;
        }
        Assert::True(threw, "Indexing past the end of a TVec<5> should throw IndexOutOfRange");
    }

    // Runtime math goes through std::sqrt and should match the constexpr results
    {
        volatile float scale = 3.0f;
        const TVec3 vec = TVec3{1, 2, 2} * static_cast<float>(scale);
        Assert::True(Math::isNearlyEqual(Math::length(vec), 9.0f), "Runtime length of (3, 6, 6) should be 9");
        Assert::True(Math::isNormalized(Math::normalize(vec)), "Runtime normalize should produce a unit vector");
        Assert::True(Math::isNearlyEqual(Math::normalize(vec), TVec3{1, 2, 2} / 3.0f), "Runtime normalize should keep direction");

        volatile double huge = 3e200;
        const TVec3d hugeVec{static_cast<double>(huge), 4e200, 0};
        Assert::True(Math::isNearlyEqual(Math::length(hugeVec), 5e200), "Runtime length shouldn't overflow for huge components");
        Assert::True(Math::isNormalized(Math::normalize(hugeVec)), "Runtime normalize of a huge vector should be unit length");
    }

    // Component aliases (rgba, uv) share storage with x/y/z/w. Constant evaluation only allows reading the
    // union member that was last written, so unlike the checks above these can only be tested at runtime.
    {
        TVec4 vec;
        vec.r = 1; vec.g = 2; vec.b = 3; vec.a = 4;
        Assert::True(vec.x == 1 && vec.y == 2 && vec.z == 3 && vec.w == 4, "rgba should alias xyzw");

        vec.x = 20;
        Assert::True(vec.r == 20 && vec.u == 20, "Writing x should be visible through r and u");
    }

    {
        TVec3 vec;
        vec.r = 1; vec.g = 2; vec.b = 3;
        Assert::True(vec * 2.0f == TVec3{2, 4, 6}, "Arithmetic should see values written through aliases");
        Assert::True(vec.u == 1 && vec.v == 2, "TVec3 aliases should all match");
        Assert::True(vec.swizzle<"bgr">() == TVec3{3, 2, 1}, "Swizzle should see values written through aliases");
    }

    {
        TVec2 vec;
        vec.r = 1; vec.g = 2;
        Assert::True(vec.x == 1 && vec.y == 2 && vec.u == 1 && vec.v == 2, "TVec2 aliases should all match");
    }

    {
        TVec<1, float> vec;
        vec.r = 5;
        Assert::True(vec.x == 5 && vec.u == 5, "TVec<1> aliases should all match");
    }

    // Compound assignment updates in place
    {
        TVec2d vec{1, 2};
        vec += TVec2d{1, 1};
        vec *= 3.0;
        vec -= 1.0;
        vec /= TVec2d{5, 4};
        Assert::True(vec == TVec2d{1, 2}, "Compound assignment should apply each operation in order");
    }

    return 0;
}
