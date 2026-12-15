#include "cppns/math/core/Vec.h"

#include <type_traits>

// Layout and type properties that matter for passing vectors around and to graphics APIs
static_assert(sizeof(TVec3) == 3 * sizeof(float));
static_assert(sizeof(TVec<8, double>) == 8 * sizeof(double));
static_assert(std::is_trivially_copyable_v<TVec4>);
static_assert(std::is_standard_layout_v<TVec4>);
static_assert(TVec4::size() == 4);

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

// Named components and indexing refer to the same values
static_assert([] {
    TVec4 vec{1, 2, 3, 4};
    vec[2] = 10;
    vec.w = 20;
    return vec.z == 10 && vec[3] == 20 && vec.x == 1 && vec[1] == 2;
}());

static_assert([] {
    TVec<6, int32> vec;
    for (size_t i = 0; i < vec.size(); ++i) {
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
static_assert(Math::reflect(TVec2{1, -1}, TVec2{0, 1}) == TVec2{1, 1});

// Component-wise
static_assert(Math::abs(TVec3i{-1, 2, -3}) == TVec3i{1, 2, 3});
static_assert(Math::min(TVec2{1, 5}, TVec2{3, 2}) == TVec2{1, 2});
static_assert(Math::max(TVec2{1, 5}, TVec2{3, 2}) == TVec2{3, 5});
static_assert(Math::clamp(TVec3{-1, 0.5f, 2}, 0.0f, 1.0f) == TVec3{0, 0.5f, 1});
static_assert(Math::lerp(TVec2{0, 10}, TVec2{10, 20}, 0.5f) == TVec2{5, 15});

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
