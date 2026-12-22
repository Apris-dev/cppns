#include "cppns/math/core/Transform.h"

#include <type_traits>

#include "cppns/math/core/Math.h"
#include "cppns/math/core/Vec.h"
#include "cppns/math/core/Quat.h"

constexpr TVec3 xAxis{1, 0, 0};
constexpr TVec3 yAxis{0, 1, 0};
constexpr TVec3 zAxis{0, 0, 1};

/*
 * Model transforms
 */

static_assert(Math::transformPoint(Math::translate(TVec3{1, 2, 3}), TVec3{1, 1, 1}) == TVec3{2, 3, 4});
static_assert(Math::transformDirection(Math::translate(TVec3{1, 2, 3}), TVec3{1, 1, 1}) == TVec3{1, 1, 1});
static_assert(Math::transformPoint(Math::scale(TVec3{2, 3, 4}), TVec3{1, 1, 1}) == TVec3{2, 3, 4});
static_assert(Math::transformDirection(Math::scale(TVec3{2, 3, 4}), TVec3{1, 1, 1}) == TVec3{2, 3, 4});
static_assert(Math::isNearlyEqual(Math::transformPoint(Math::rotate(zAxis, Math::radians(90.0f)), xAxis), yAxis));

// rotate is the quaternion rotation as a matrix
static_assert(Math::rotate(TVec3{1, 2, 3}, 0.7f) == Math::toMat4(TQuat::fromAxisAngle(TVec3{1, 2, 3}, 0.7f)));

// The memory order is an optional template argument, and only changes the storage
static_assert(std::is_same_v<decltype(Math::translate<Matrix::Order::COLUMN_MAJOR>(xAxis)), TMat<4, 4, float, Matrix::Order::COLUMN_MAJOR>>);
static_assert(Math::translate<Matrix::Order::COLUMN_MAJOR>(TVec3{1, 2, 3}) == TMat<4, 4, float, Matrix::Order::COLUMN_MAJOR>(Math::translate(TVec3{1, 2, 3})));

// Column-major puts the translation in elements 12 to 14, which is where GLSL and glm expect it
static_assert([] {
    const auto columnMajor = Math::translate<Matrix::Order::COLUMN_MAJOR>(TVec3{1, 2, 3});
    const auto rowMajor = Math::translate(TVec3{1, 2, 3});
    return columnMajor.data()[12] == 1 && columnMajor.data()[13] == 2 && columnMajor.data()[14] == 3
        && rowMajor.data()[3] == 1 && rowMajor.data()[7] == 2 && rowMajor.data()[11] == 3;
}());

// Each matrix-taking overload multiplies on the left, so the last one applied is the first to affect vectors:
// scale (1, 0, 0) to (2, 0, 0), rotate that to (0, 2, 0), then translate it to (10, 2, 0)
static_assert([] {
    TMat4 model = TMat4::identity();
    model = Math::translate(model, TVec3{10, 0, 0});
    model = Math::rotate(model, zAxis, Math::radians(90.0f));
    model = Math::scale(model, TVec3{2, 2, 2});
    return Math::isNearlyEqual(Math::transformPoint(model, xAxis), TVec3{10, 2, 0})
        && Math::isNearlyEqual(model, Math::translate(TVec3{10, 0, 0}) * Math::rotate(zAxis, Math::radians(90.0f)) * Math::scale(TVec3{2, 2, 2}));
}());

static_assert(Math::isNearlyEqual(Math::rotate(TMat4::identity(), TQuat::fromAxisAngle(xAxis, 1.2f)), Math::rotate(TMat4::identity(), xAxis, 1.2f)));

// The overloads keep the input matrix's memory order
static_assert(std::is_same_v<decltype(Math::scale(TMat<4, 4, double, Matrix::Order::COLUMN_MAJOR>(), TVec3d{})), TMat<4, 4, double, Matrix::Order::COLUMN_MAJOR>>);

/*
 * Camera
 */

// A view matrix moves the eye to the origin and the target onto the view direction, without stretching anything
template <Transform::Handedness THandedness>
constexpr static bool isViewCorrect(const TVec3d& inEye, const TVec3d& inTarget, const TVec3d& inUp) {
    const TMat4d view = Math::lookAt(inEye, inTarget, inUp, THandedness);
    const double viewDirection = THandedness == Transform::Handedness::RIGHT ? -1.0 : 1.0;
    const double distance = Math::distance(inEye, inTarget);

    // A point straight above the eye, as far as inUp allows when it isn't perpendicular to the view direction
    const TVec3d forward = Math::normalize(inTarget - inEye);
    const TVec3d trueUp = Math::normalize(inUp - Math::dot(inUp, forward) * forward);

    const TVec3d somePoint{3, -2, 7};
    const TVec3d otherPoint{-1, 4, 0.5};

    return Math::isNearlyEqual(Math::transformPoint(view, inEye), TVec3d())
        && Math::isNearlyEqual(Math::transformPoint(view, inTarget), TVec3d{0, 0, viewDirection * distance})
        && Math::isNearlyEqual(Math::transformPoint(view, inEye + trueUp), TVec3d{0, 1, 0})
        && Math::isNearlyEqual(Math::distance(Math::transformPoint(view, somePoint), Math::transformPoint(view, otherPoint)), Math::distance(somePoint, otherPoint));
}

static_assert(isViewCorrect<Transform::Handedness::RIGHT>(TVec3d{1, 2, 3}, TVec3d{1, 2, -7}, TVec3d{0, 1, 0}));
static_assert(isViewCorrect<Transform::Handedness::LEFT>(TVec3d{1, 2, 3}, TVec3d{1, 2, -7}, TVec3d{0, 1, 0}));
static_assert(isViewCorrect<Transform::Handedness::RIGHT>(TVec3d{-4, 0.5, 2}, TVec3d{3, 1, -1}, TVec3d{0.2, 3, 1}));
static_assert(isViewCorrect<Transform::Handedness::LEFT>(TVec3d{-4, 0.5, 2}, TVec3d{3, 1, -1}, TVec3d{0.2, 3, 1}));

// +X is the camera's right: looking down world -Z with +Y up, that's world +X when right-handed and -X when left-handed
static_assert(Math::isNearlyEqual(Math::transformPoint(Math::lookAt(TVec3d(), TVec3d{0, 0, -1}, TVec3d{0, 1, 0}), TVec3d{1, 0, -1}), TVec3d{1, 0, -1}));
static_assert(Math::isNearlyEqual(Math::transformPoint(Math::lookAt(TVec3d(), TVec3d{0, 0, -1}, TVec3d{0, 1, 0}, Transform::Handedness::LEFT), TVec3d{-1, 0, -1}), TVec3d{1, 0, 1}));

// inUp's length doesn't matter
static_assert(Math::isNearlyEqual(Math::lookAt(TVec3{1, 2, 3}, TVec3(), TVec3{0, 5, 0}), Math::lookAt(TVec3{1, 2, 3}, TVec3(), yAxis)));

/*
 * Projections
 */

// The near and far planes map to the depth range's ends, and the frustum's edges to +-1
template <Transform::Handedness THandedness, Transform::DepthRange TDepthRange>
constexpr static bool isPerspectiveCorrect() {
    constexpr double fovY = Math::radians(60.0);
    constexpr double aspect = 16.0 / 9.0;
    constexpr double nearDistance = 0.5;
    constexpr double farDistance = 200.0;

    const TMat4d projection = Math::perspective(fovY, aspect, nearDistance, farDistance, THandedness, TDepthRange);
    const double viewDirection = THandedness == Transform::Handedness::RIGHT ? -1.0 : 1.0;
    const double nearDepth = TDepthRange == Transform::DepthRange::ZERO_TO_ONE ? 0.0 : -1.0;

    // Half the frustum's height at a given distance
    const double halfHeightPerDistance = Math::tan(fovY / 2);
    const auto cornerAt = [&](const double inDistance) {
        return TVec3d{halfHeightPerDistance * inDistance * aspect, halfHeightPerDistance * inDistance, viewDirection * inDistance};
    };

    const TVec3d nearCorner = Math::transformPoint(projection, cornerAt(nearDistance));
    const TVec3d farCorner = Math::transformPoint(projection, cornerAt(farDistance));
    const TVec3d middle = Math::transformPoint(projection, TVec3d{0, 0, viewDirection * (nearDistance + farDistance) / 2});

    return Math::isNearlyEqual(nearCorner, TVec3d{1, 1, nearDepth})
        && Math::isNearlyEqual(farCorner, TVec3d{1, 1, 1})
        // Perspective depth isn't linear: the halfway point is already most of the way to the far plane
        && middle.z > 0.99;
}

static_assert(isPerspectiveCorrect<Transform::Handedness::RIGHT, Transform::DepthRange::ZERO_TO_ONE>());
static_assert(isPerspectiveCorrect<Transform::Handedness::RIGHT, Transform::DepthRange::NEGATIVE_ONE_TO_ONE>());
static_assert(isPerspectiveCorrect<Transform::Handedness::LEFT, Transform::DepthRange::ZERO_TO_ONE>());
static_assert(isPerspectiveCorrect<Transform::Handedness::LEFT, Transform::DepthRange::NEGATIVE_ONE_TO_ONE>());

// Swapping the planes gives reversed-Z: near maps to 1 and far to 0
static_assert([] {
    const TMat4d reversed = Math::perspective(Math::radians(60.0), 1.0, 200.0, 0.5);
    return Math::isNearlyEqual(Math::transformPoint(reversed, TVec3d{0, 0, -0.5}).z, 1.0)
        && Math::isNearlyZero(Math::transformPoint(reversed, TVec3d{0, 0, -200}).z);
}());

template <Transform::Handedness THandedness, Transform::DepthRange TDepthRange>
constexpr static bool isOrthoCorrect() {
    const TMat4d projection = Math::ortho(-4.0, 6.0, -1.0, 3.0, -2.0, 10.0, THandedness, TDepthRange);
    const double viewDirection = THandedness == Transform::Handedness::RIGHT ? -1.0 : 1.0;
    const double nearDepth = TDepthRange == Transform::DepthRange::ZERO_TO_ONE ? 0.0 : -1.0;

    return Math::isNearlyEqual(Math::transformPoint(projection, TVec3d{-4, -1, viewDirection * -2}), TVec3d{-1, -1, nearDepth})
        && Math::isNearlyEqual(Math::transformPoint(projection, TVec3d{6, 3, viewDirection * 10}), TVec3d{1, 1, 1})
        // Orthographic depth is linear, so the middle of the box is the middle of the range
        && Math::isNearlyEqual(Math::transformPoint(projection, TVec3d{1, 1, viewDirection * 4}), TVec3d{0, 0, (nearDepth + 1) / 2});
}

static_assert(isOrthoCorrect<Transform::Handedness::RIGHT, Transform::DepthRange::ZERO_TO_ONE>());
static_assert(isOrthoCorrect<Transform::Handedness::RIGHT, Transform::DepthRange::NEGATIVE_ONE_TO_ONE>());
static_assert(isOrthoCorrect<Transform::Handedness::LEFT, Transform::DepthRange::ZERO_TO_ONE>());
static_assert(isOrthoCorrect<Transform::Handedness::LEFT, Transform::DepthRange::NEGATIVE_ONE_TO_ONE>());

// A whole model-view-projection chain puts a point in front of the camera inside the clip volume
static_assert([] {
    const TMat4 model = Math::translate(TVec3{0, 0, -5}) * Math::rotate(yAxis, 0.5f);
    const TMat4 view = Math::lookAt(TVec3{0, 1, 3}, TVec3{0, 0, -5}, yAxis);
    const TMat4 projection = Math::perspective(Math::radians(70.0f), 4.0f / 3.0f, 0.1f, 100.0f);
    const TVec3 clip = Math::transformPoint(projection * view * model, TVec3{0.5f, 0.5f, 0.5f});
    return clip.x > -1 && clip.x < 1 && clip.y > -1 && clip.y < 1 && clip.z > 0 && clip.z < 1;
}());

template <typename TFunction>
static bool doesThrowInvalidProjection(const TFunction inFunction) {
    try {
        [[maybe_unused]] const auto matrix = inFunction();
    } catch (const Error::Math::InvalidProjection&) {
        return true;
    }
    return false;
}

template <typename TFunction>
static bool doesThrowDegenerateView(const TFunction inFunction) {
    try {
        [[maybe_unused]] const auto matrix = inFunction();
    } catch (const Error::Math::DegenerateView&) {
        return true;
    }
    return false;
}

cppns_main() {

    // Runtime trig goes through std::, and should give the same projections as the compile-time checks
    {
        volatile double fovDegrees = 60.0;
        const TMat4d runtime = Math::perspective(Math::radians(static_cast<double>(fovDegrees)), 16.0 / 9.0, 0.5, 200.0);
        constexpr TMat4d compileTime = Math::perspective(Math::radians(60.0), 16.0 / 9.0, 0.5, 200.0);
        Assert::True(Math::isNearlyEqual(runtime, compileTime), "Runtime perspective should match the constexpr result");
        Assert::True(isPerspectiveCorrect<Transform::Handedness::RIGHT, Transform::DepthRange::ZERO_TO_ONE>(), "Runtime perspective should map the frustum");
        Assert::True(isViewCorrect<Transform::Handedness::LEFT>(TVec3d{-4, 0.5, 2}, TVec3d{3, 1, -1}, TVec3d{0.2, 3, 1}), "Runtime lookAt should map the view");
    }

    // Parameters that can't form a projection throw instead of producing infinities or NaN
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(0.0f, 1.0f, 0.1f, 100.0f); }), "A zero field of view should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(Constants::pi<float>, 1.0f, 0.1f, 100.0f); }), "A field of view of pi should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(1.0f, 0.0f, 0.1f, 100.0f); }), "A zero aspect ratio should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(1.0f, 1.0f, 0.0f, 100.0f); }), "A near plane at the camera should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(1.0f, 1.0f, -1.0f, 100.0f); }), "A near plane behind the camera should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(1.0f, 1.0f, 5.0f, 5.0f); }), "Equal near and far planes should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::perspective(Limits::nan<float>, 1.0f, 0.1f, 100.0f); }), "A NaN field of view should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::ortho(1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f); }), "A zero width should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::ortho(0.0f, 1.0f, 2.0f, 2.0f, 0.0f, 1.0f); }), "A zero height should throw");
    Assert::True(doesThrowInvalidProjection([] { return Math::ortho(0.0f, 1.0f, 0.0f, 1.0f, 3.0f, 3.0f); }), "A zero depth should throw");

    // Ortho allows a near plane behind the camera, unlike perspective
    Assert::False(doesThrowInvalidProjection([] { return Math::ortho(0.0f, 1.0f, 0.0f, 1.0f, -5.0f, 5.0f); }), "Ortho should allow a negative near plane");

    Assert::True(doesThrowDegenerateView([] { return Math::lookAt(TVec3{1, 2, 3}, TVec3{1, 2, 3}, yAxis); }), "An eye at the target should throw");
    Assert::True(doesThrowDegenerateView([] { return Math::lookAt(TVec3(), TVec3{0, 5, 0}, yAxis); }), "An up along the view direction should throw");
    Assert::True(doesThrowDegenerateView([] { return Math::lookAt(TVec3(), TVec3{0, -5, 0}, yAxis); }), "An up opposite the view direction should throw");
    Assert::True(doesThrowDegenerateView([] { return Math::lookAt(TVec3(), TVec3{0, 0, -1}, TVec3()); }), "A zero up should throw");

    return 0;
}
