#include "cppns/math/core/Quat.h"

#include <type_traits>

// Layout and type properties that matter for handing quaternions to other APIs
static_assert(sizeof(TQuat) == 4 * sizeof(float));
static_assert(sizeof(TQuatd) == 4 * sizeof(double));
static_assert(std::is_trivially_copyable_v<TQuat> && std::is_standard_layout_v<TQuat>);

// Default construction is the identity, and components are given in storage order
static_assert(TQuat() == TQuat{0, 0, 0, 1});
static_assert(TQuat::identity() == TQuat());
static_assert([] {
    constexpr TQuat quat{1, 2, 3, 4};
    return quat.x == 1 && quat.y == 2 && quat.z == 3 && quat.w == 4;
}());

// Conversions follow TVec and TMat: implicit only when nothing can be lost
static_assert(std::is_convertible_v<TQuat, TQuatd>);
static_assert(!std::is_convertible_v<TQuatd, TQuat>);
static_assert(std::is_constructible_v<TQuat, TQuatd>);
static_assert(!std::is_convertible_v<float, TQuat>);
static_assert(std::is_same_v<decltype(TQuat() * TQuatd()), TQuatd>);

constexpr TVec3 xAxis{1, 0, 0};
constexpr TVec3 yAxis{0, 1, 0};
constexpr TVec3 zAxis{0, 0, 1};

constexpr TQuat quarterX = TQuat::fromAxisAngle(xAxis, Math::radians(90.0f));
constexpr TQuat quarterZ = TQuat::fromAxisAngle(zAxis, Math::radians(90.0f));

// A quarter turn follows the right-hand rule: X to Y around Z, Y to Z around X, Z to X around Y
static_assert(Math::isNearlyEqual(quarterZ * xAxis, yAxis));
static_assert(Math::isNearlyEqual(quarterX * yAxis, zAxis));
static_assert(Math::isNearlyEqual(TQuat::fromAxisAngle(yAxis, Math::radians(90.0f)) * zAxis, xAxis));

// The axis doesn't need to be unit length, and a zero axis is no rotation
static_assert(Math::isNearlyEqual(TQuat::fromAxisAngle(TVec3{0, 0, 5}, 1.0f), TQuat::fromAxisAngle(zAxis, 1.0f)));
static_assert(TQuat::fromAxisAngle(TVec3(), 1.0f) == TQuat());

// a * b applies b first, like matrices with column vectors
static_assert(Math::isNearlyEqual((quarterZ * quarterX) * yAxis, quarterZ * (quarterX * yAxis)));
static_assert(Math::isNearlyEqual((quarterZ * quarterX) * yAxis, zAxis));
static_assert(Math::isNearlyEqual((quarterX * quarterZ) * yAxis, -xAxis));
static_assert(TQuat() * quarterZ == quarterZ && quarterZ * TQuat() == quarterZ);
static_assert([] {
    TQuat quat = quarterZ;
    quat *= quarterX;
    return quat == quarterZ * quarterX;
}());

// Inverses
static_assert(Math::isNearlyEqual(quarterZ * Math::conjugate(quarterZ), TQuat()));
static_assert(Math::isNearlyEqual(Math::inverse(quarterZ * 3.0f) * (quarterZ * 3.0f), TQuat()));

// Normalizing
static_assert(Math::isNormalized(Math::normalize(TQuat{1, 2, 3, 4})));
static_assert(Math::normalize(TQuat{0, 0, 0, 0}) == TQuat());
static_assert(Math::isNormalized(quarterZ) && !Math::isNormalized(quarterZ * 2.0f));

// q and -q are the same rotation, but not the same components
static_assert(Math::isSameRotation(quarterZ, -quarterZ) && !Math::isNearlyEqual(quarterZ, -quarterZ));
static_assert(Math::isNearlyEqual(-quarterZ * xAxis, yAxis));

// Matrices rotate the same way as the quaternion they came from, in either order, and convert back
template <Matrix::Order TOrder>
constexpr static bool matchesMatrix(const TQuat& inQuat) {
    constexpr TVec3 vec{0.3f, -1.2f, 2.5f};
    return Math::isNearlyEqual(Math::toMat3<TOrder>(inQuat) * vec, inQuat * vec)
        && Math::isNearlyEqual(Math::toMat4<TOrder>(inQuat) * TVec4{vec, 1}, TVec4{inQuat * vec, 1})
        && Math::isSameRotation(TQuat::fromMatrix(Math::toMat3<TOrder>(inQuat)), inQuat)
        && Math::isSameRotation(TQuat::fromMatrix(Math::toMat4<TOrder>(inQuat)), inQuat);
}

// One rotation for each of fromMatrix's branches: mostly w (a small angle), then mostly x, y or z (near half turns)
constexpr TQuat variedRotations[] = {
    TQuat::fromAxisAngle(TVec3{1, 2, 3}, 0.4f),
    TQuat::fromAxisAngle(TVec3{1, 0.1f, 0.2f}, 3.0f),
    TQuat::fromAxisAngle(TVec3{0.1f, 1, 0.2f}, 3.0f),
    TQuat::fromAxisAngle(TVec3{0.2f, 0.1f, 1}, 3.0f)
};

static_assert([] {
    for (const TQuat& quat : variedRotations) {
        if (!matchesMatrix<Matrix::Order::ROW_MAJOR>(quat) || !matchesMatrix<Matrix::Order::COLUMN_MAJOR>(quat)) {
            return false;
        }
    }
    return true;
}());

static_assert(Math::toMat3(TQuat()) == TMat3::identity() && Math::toMat4(TQuat()) == TMat4::identity());

// fromTo turns one direction into another along the shortest arc
static_assert(Math::isNearlyEqual(TQuat::fromTo(xAxis, yAxis) * xAxis, yAxis));
static_assert(Math::isNearlyEqual(TQuat::fromTo(TVec3{2, 0, 0}, TVec3{0, 0, 7}) * xAxis, zAxis));
static_assert(Math::isNearlyEqual(Math::axis(TQuat::fromTo(xAxis, yAxis)), zAxis));
static_assert(Math::isNearlyEqual(Math::angle(TQuat::fromTo(xAxis, yAxis)), Constants::pi<float> / 2));
static_assert(Math::isNearlyEqual(TQuat::fromTo(TVec3{1, 2, 3}, TVec3{1, 2, 3}), TQuat()));
static_assert(TQuat::fromTo(TVec3(), yAxis) == TQuat());

// Opposite directions are half a turn around some perpendicular axis
static_assert(Math::isNearlyEqual(TQuat::fromTo(xAxis, -xAxis) * xAxis, -xAxis));
static_assert(Math::isNearlyEqual(TQuat::fromTo(zAxis, -zAxis) * zAxis, -zAxis));
static_assert([] {
    constexpr TVec3 direction = Math::normalize(TVec3{1, 2, 3});
    return Math::isNearlyEqual(TQuat::fromTo(direction * 4.0f, -direction) * direction, -direction);
}());

// Euler angles apply X, then Y, then Z
static_assert(Math::isNearlyEqual(TQuat::fromEuler(TVec3{0.7f, 0, 0}), TQuat::fromAxisAngle(xAxis, 0.7f)));
static_assert(Math::isNearlyEqual(TQuat::fromEuler(TVec3{0.3f, -0.5f, 1.2f}),
    TQuat::fromAxisAngle(zAxis, 1.2f) * TQuat::fromAxisAngle(yAxis, -0.5f) * TQuat::fromAxisAngle(xAxis, 0.3f)));

// toEuler is the inverse, for q and the equivalent -q
static_assert(Math::isNearlyEqual(Math::toEuler(TQuat::fromEuler(TVec3{0.3f, -0.5f, 1.2f})), TVec3{0.3f, -0.5f, 1.2f}));
static_assert(Math::isNearlyEqual(Math::toEuler(-TQuat::fromEuler(TVec3{-2.9f, 1.1f, 3.0f})), TVec3{-2.9f, 1.1f, 3.0f}));

// At gimbal lock only X - Z (Y = pi/2) or X + Z (Y = -pi/2) is defined, so X becomes 0 and Z takes the rest
static_assert([] {
    const TQuatd locked = TQuatd::fromEuler(TVec3d{0.3, Constants::pi<double> / 2, 0.2});
    const TVec3d angles = Math::toEuler(locked);
    return angles.x == 0.0 && Math::isNearlyEqual(angles.y, Constants::pi<double> / 2) && Math::isNearlyEqual(angles.z, -0.1)
        && Math::isSameRotation(TQuatd::fromEuler(angles), locked);
}());

static_assert([] {
    const TQuatd locked = TQuatd::fromEuler(TVec3d{0.3, -Constants::pi<double> / 2, 0.2});
    const TVec3d angles = Math::toEuler(locked);
    return angles.x == 0.0 && Math::isNearlyEqual(angles.y, -Constants::pi<double> / 2) && Math::isNearlyEqual(angles.z, 0.5)
        && Math::isSameRotation(TQuatd::fromEuler(angles), locked);
}());

// angle and axis recover fromAxisAngle's inputs
static_assert(Math::isNearlyEqual(Math::angle(TQuat::fromAxisAngle(TVec3{1, 2, 2}, 1.1f)), 1.1f));
static_assert(Math::isNearlyEqual(Math::axis(TQuat::fromAxisAngle(TVec3{1, 2, 2}, 1.1f)), TVec3{1, 2, 2} / 3.0f));
static_assert(Math::isNearlyEqual(Math::angle(-quarterX), Math::angle(quarterX)) && Math::isNearlyEqual(Math::axis(-quarterX), xAxis));
static_assert(Math::angle(TQuat()) == 0.0f && Math::axis(TQuat()) == zAxis);

// More than half a turn is the shorter rotation the other way
static_assert(Math::isNearlyEqual(Math::angle(TQuat::fromAxisAngle(zAxis, 4.0f)), Constants::tau<float> - 4.0f));
static_assert(Math::isNearlyEqual(Math::axis(TQuat::fromAxisAngle(zAxis, 4.0f)), -zAxis));

// Interpolation
constexpr TQuat start = TQuat::fromAxisAngle(zAxis, 0.2f);
constexpr TQuat end = TQuat::fromAxisAngle(zAxis, 1.4f);

static_assert(Math::slerp(start, end, 0.0f) == start);
static_assert(Math::isNearlyEqual(Math::slerp(start, end, 1.0f), end));
static_assert(Math::isNearlyEqual(Math::slerp(start, end, 0.25f), TQuat::fromAxisAngle(zAxis, 0.5f)));
static_assert(Math::isSameRotation(Math::slerp(start, -end, 0.5f), Math::slerp(start, end, 0.5f)));
static_assert(Math::isNearlyEqual(Math::slerp(start, start, 0.5f), start));
static_assert(Math::isNormalized(Math::nlerp(start, end, 0.3f)));
static_assert(Math::isSameRotation(Math::nlerp(start, end, 0.5f), Math::slerp(start, end, 0.5f)));
static_assert(Math::isSameRotation(Math::nlerp(start, -end, 0.5f), Math::nlerp(start, end, 0.5f)));

// Every combination of Euler angles in range round trips, including the equivalent -q
template <typename TType>
static bool doEulerAnglesRoundTrip() {
    for (int xStep = -6; xStep <= 6; ++xStep) {
        for (int yStep = -6; yStep <= 6; ++yStep) {
            for (int zStep = -6; zStep <= 6; ++zStep) {
                const TVec<3, TType> angles{TType(xStep) * TType(0.5), TType(yStep) * TType(0.25), TType(zStep) * TType(0.5)};
                const auto quat = TQuaternion<TType>::fromEuler(angles);
                if (!Math::isNearlyEqual(Math::toEuler(quat), angles) || !Math::isNearlyEqual(Math::toEuler(-quat), angles)) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Close to gimbal lock individual angles are poorly defined, but the rotation they describe must still match
template <typename TType>
static bool doNearLockRotationsRoundTrip() {
    constexpr TType offsets[] = {TType(0), TType(1e-7), TType(1e-5), TType(1e-3), TType(1e-2)};
    for (const TType offset : offsets) {
        for (const TType sign : {TType(1), TType(-1)}) {
            for (int step = -6; step <= 6; ++step) {
                const TVec<3, TType> angles{TType(step) * TType(0.5), sign * (Constants::pi<TType> / TType(2) - offset), TType(0.7) - TType(step) * TType(0.3)};
                const auto quat = TQuaternion<TType>::fromEuler(angles);
                if (!Math::isSameRotation(TQuaternion<TType>::fromEuler(Math::toEuler(quat)), quat)) {
                    return false;
                }
            }
        }
    }
    return true;
}

// slerp moves at a constant angular speed
template <typename TType>
static bool isSlerpConstantSpeed() {
    const auto from = TQuaternion<TType>::fromAxisAngle(TVec<3, TType>{1, -2, 0.5}, TType(0.3));
    const auto to = TQuaternion<TType>::fromAxisAngle(TVec<3, TType>{0.2, 1, 3}, TType(2.2));
    const TType total = Math::angle(Math::conjugate(from) * to);
    for (int step = 0; step <= 10; ++step) {
        const TType t = TType(step) / TType(10);
        const TType travelled = Math::angle(Math::conjugate(from) * Math::slerp(from, to, t));
        if (!Math::isNearlyEqual(travelled, t * total)) {
            return false;
        }
    }
    return true;
}

cppns_main() {

    // Runtime trig goes through std::, and should match the compile-time results
    {
        volatile float angle = 90.0f;
        const TQuat runtime = TQuat::fromAxisAngle(zAxis, Math::radians(static_cast<float>(angle)));
        Assert::True(Math::isNearlyEqual(runtime, quarterZ), "Runtime fromAxisAngle should match the constexpr result");
        Assert::True(Math::isNearlyEqual(runtime * xAxis, yAxis), "Runtime rotation should turn X into Y");
    }

    Assert::True(doEulerAnglesRoundTrip<float>(), "float Euler angles should round trip through a quaternion");
    Assert::True(doEulerAnglesRoundTrip<double>(), "double Euler angles should round trip through a quaternion");
    Assert::True(doNearLockRotationsRoundTrip<float>(), "float rotations near gimbal lock should survive toEuler");
    Assert::True(doNearLockRotationsRoundTrip<double>(), "double rotations near gimbal lock should survive toEuler");
    Assert::True(isSlerpConstantSpeed<float>(), "float slerp should move at a constant angular speed");
    Assert::True(isSlerpConstantSpeed<double>(), "double slerp should move at a constant angular speed");

    // A zero quaternion has no inverse
    {
        bool threw = false;
        try {
            [[maybe_unused]] const TQuat inverse = Math::inverse(TQuat{0, 0, 0, 0});
        } catch (const Error::Math::ZeroQuaternion&) {
            threw = true;
        }
        Assert::True(threw, "Inverting a zero quaternion should throw ZeroQuaternion");
    }

    return 0;
}
