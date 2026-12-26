#pragma once

#include "cppns/math/core/Quat.h"

/*
 * 4x4 transforms for column vectors (m * v), similar to glm's matrix_transform and matrix_clip_space.
 *
 * The overloads that take a matrix multiply it on the left: translate(m, t) is m * translate(t). So, like glm,
 *   m = translate(m, position); m = rotate(m, axis, angle); m = scale(m, size);
 * builds a matrix that scales first, then rotates, then translates.
 *
 * View and projection matrices depend on two conventions that graphics APIs disagree on, so they take both as
 * parameters:
 *   - Transform::Handedness: Right (the default, like glm, OpenGL and Vulkan) has the camera looking down -Z in view
 *     space. Left (D3D, Unity, Unreal) has it looking down +Z.
 *   - Transform::DepthRange: the clip-space depth that the near and far planes map to. ZeroToOne (the default) is what
 *     Vulkan, D3D, Metal and WebGPU use. NegativeOneToOne is OpenGL's default.
 * Vulkan's clip space also has Y pointing down. Flip it with a negative viewport height, or by negating m(1, 1).
 *
 * The factories take the memory order as an optional template argument, e.g. Math::perspective<Matrix::Order::ColumnMajor>(...).
 */

namespace Error::Math {
    CREATE_ERROR_TYPE(InvalidProjection, "Invalid Projection", "A projection needs distinct near and far planes and a non-zero width and height. A perspective projection also needs both planes in front of the camera, a positive aspect ratio and a field of view between 0 and pi.", Error::Runtime);
    CREATE_ERROR_TYPE(DegenerateView, "Degenerate View", "lookAt needs an eye position distinct from the target, and an up direction that isn't parallel to the view direction", Error::Runtime);
}

namespace Transform {
    // Which way a camera looks in view space
    enum class Handedness : uint8 {
        // Down -Z, with +X right and +Y up (glm, OpenGL, Vulkan)
        RIGHT,
        // Down +Z, with +X right and +Y up (D3D, Unity, Unreal)
        LEFT
    };

    // The clip-space depth range the near and far planes map to
    enum class DepthRange : uint8 {
        // Vulkan, D3D, Metal and WebGPU
        ZERO_TO_ONE,
        // OpenGL's default
        NEGATIVE_ONE_TO_ONE
    };
}

namespace Math {

    /*
     * Model transforms
     */

    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> translate(const TVec<3, TType>& inOffset) {
        TMat<4, 4, TType, TOrder> result = TMat<4, 4, TType, TOrder>::identity();
        result(0, 3) = inOffset.x;
        result(1, 3) = inOffset.y;
        result(2, 3) = inOffset.z;
        return result;
    }

    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> scale(const TVec<3, TType>& inFactors) {
        TMat<4, 4, TType, TOrder> result = TMat<4, 4, TType, TOrder>::identity();
        result(0, 0) = inFactors.x;
        result(1, 1) = inFactors.y;
        result(2, 2) = inFactors.z;
        return result;
    }

    // A rotation of inRadians around inAxis, following the right-hand rule like TQuaternion::fromAxisAngle
    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> rotate(const TVec<3, TType>& inAxis, const TType inRadians) {
        return toMat4<TOrder>(TQuaternion<TType>::fromAxisAngle(inAxis, inRadians));
    }

    // inMatrix * translate(inOffset): the translation applies to vectors before inMatrix does
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> translate(const TMat<4, 4, TType, TOrder>& inMatrix, const TVec<3, TType>& inOffset) {
        return inMatrix * translate<TOrder>(inOffset);
    }

    // inMatrix * scale(inFactors): the scale applies to vectors before inMatrix does
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> scale(const TMat<4, 4, TType, TOrder>& inMatrix, const TVec<3, TType>& inFactors) {
        return inMatrix * scale<TOrder>(inFactors);
    }

    // inMatrix * rotate(inAxis, inRadians): the rotation applies to vectors before inMatrix does
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> rotate(const TMat<4, 4, TType, TOrder>& inMatrix, const TVec<3, TType>& inAxis, const TType inRadians) {
        return inMatrix * rotate<TOrder>(inAxis, inRadians);
    }

    // inMatrix * the rotation inRotation describes
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> rotate(const TMat<4, 4, TType, TOrder>& inMatrix, const TQuaternion<TType>& inRotation) {
        return inMatrix * toMat4<TOrder>(inRotation);
    }

    /*
     * Camera
     */

    // The view matrix for a camera at inEye looking at inTarget. inUp only needs to point roughly up: it can be any
    // length and doesn't need to be perpendicular to the view direction. Throws Error::Math::DegenerateView if inEye is
    // inTarget, or inUp is zero or parallel to the view direction.
    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> lookAt(const TVec<3, TType>& inEye, const TVec<3, TType>& inTarget, const TVec<3, TType>& inUp,
                                                             const Transform::Handedness inHandedness = Transform::Handedness::RIGHT) {
        const TVec<3, TType> toTarget = inTarget - inEye;
        if (lengthSquared(toTarget) == TType(0)) {
            throw Error::Math::DegenerateView();
        }

        const bool isRightHanded = inHandedness == Transform::Handedness::RIGHT;
        const TVec<3, TType> forward = normalize(toTarget);

        // Before normalizing, its length is |up| * sin(angle between up and forward), so this also catches an up that is
        // zero or parallel to forward
        const TVec<3, TType> sideDirection = isRightHanded ? cross(forward, inUp) : cross(inUp, forward);
        if (lengthSquared(sideDirection) <= square(tolerance<TType>) * lengthSquared(inUp)) {
            throw Error::Math::DegenerateView();
        }

        // The camera's axes in world space: +X right, +Y up, and +Z backwards when right-handed or forwards when left-handed
        const TVec<3, TType> side = normalize(sideDirection);
        const TVec<3, TType> up = isRightHanded ? cross(side, forward) : cross(forward, side);
        const TVec<3, TType> depth = isRightHanded ? -forward : forward;

        return {
            side.x, side.y, side.z, -dot(side, inEye),
            up.x, up.y, up.z, -dot(up, inEye),
            depth.x, depth.y, depth.z, -dot(depth, inEye),
            0, 0, 0, 1
        };
    }

    // A perspective projection. inFovY is the vertical field of view in radians and inAspect is width / height. inNear
    // and inFar are distances in front of the camera. For reversed-Z, which spreads depth precision more evenly, pass
    // the far distance as inNear and the near distance as inFar: the near plane then maps to 1 and the far plane to 0.
    // Throws Error::Math::InvalidProjection for parameters that can't form a projection.
    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> perspective(const TType inFovY, const TType inAspect, const TType inNear, const TType inFar,
                                                                  const Transform::Handedness inHandedness = Transform::Handedness::RIGHT,
                                                                  const Transform::DepthRange inDepthRange = Transform::DepthRange::ZERO_TO_ONE) {
        // Written as !(a > b) so NaN fails too
        if (!(inFovY > TType(0)) || !(inFovY < Constants::pi<TType>) || !(inAspect > TType(0)) || !(inNear > TType(0)) || !(inFar > TType(0)) || inNear == inFar) {
            throw Error::Math::InvalidProjection();
        }

        const TType focalLength = TType(1) / tan(inFovY / TType(2));
        const TType depthLength = inFar - inNear;

        // View-space z of a point in front of the camera has this sign, and clip-space w becomes its distance
        const TType viewDirection = inHandedness == Transform::Handedness::RIGHT ? TType(-1) : TType(1);

        // Clip z = depthScale * view z + depthOffset, which after dividing by w maps the near plane to 0 or -1 and the
        // far plane to 1
        const bool isZeroToOne = inDepthRange == Transform::DepthRange::ZERO_TO_ONE;
        const TType depthScale = viewDirection * (isZeroToOne ? inFar : inFar + inNear) / depthLength;
        const TType depthOffset = -(isZeroToOne ? TType(1) : TType(2)) * inFar * inNear / depthLength;

        return {
            focalLength / inAspect, 0, 0, 0,
            0, focalLength, 0, 0,
            0, 0, depthScale, depthOffset,
            0, 0, viewDirection, 0
        };
    }

    // An orthographic projection of the box from inLeft to inRight, inBottom to inTop, and inNear to inFar in front of
    // the camera. Throws Error::Math::InvalidProjection if any pair of opposite sides is equal.
    template <Matrix::Order TOrder = Matrix::Order::ROW_MAJOR, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> ortho(const TType inLeft, const TType inRight, const TType inBottom, const TType inTop,
                                                            const TType inNear, const TType inFar,
                                                            const Transform::Handedness inHandedness = Transform::Handedness::RIGHT,
                                                            const Transform::DepthRange inDepthRange = Transform::DepthRange::ZERO_TO_ONE) {
        const TType width = inRight - inLeft;
        const TType height = inTop - inBottom;
        const TType depthLength = inFar - inNear;
        // isReal also rejects NaN and infinite sizes
        if (width == TType(0) || height == TType(0) || depthLength == TType(0) || !isReal(width) || !isReal(height) || !isReal(depthLength)) {
            throw Error::Math::InvalidProjection();
        }

        const TType viewDirection = inHandedness == Transform::Handedness::RIGHT ? TType(-1) : TType(1);
        const bool isZeroToOne = inDepthRange == Transform::DepthRange::ZERO_TO_ONE;
        const TType depthScale = viewDirection * (isZeroToOne ? TType(1) : TType(2)) / depthLength;
        const TType depthOffset = -(isZeroToOne ? inNear : inFar + inNear) / depthLength;

        return {
            TType(2) / width, 0, 0, -(inRight + inLeft) / width,
            0, TType(2) / height, 0, -(inTop + inBottom) / height,
            0, 0, depthScale, depthOffset,
            0, 0, 0, 1
        };
    }

    /*
     * Applying transforms
     */

    // inPoint transformed as a position (w = 1), divided by the resulting w. For a projection that's the perspective
    // divide, which needs the point not to be on the camera's plane (where w is 0).
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TVec<3, TType> transformPoint(const TMat<4, 4, TType, TOrder>& inMatrix, const TVec<3, TType>& inPoint) {
        const TVec<4, TType> result = inMatrix * TVec<4, TType>{inPoint, 1};
        return TVec<3, TType>{result.x, result.y, result.z} / result.w;
    }

    // inDirection transformed as a direction (w = 0), so translation doesn't affect it
    template <Is::FloatingPoint TType, Matrix::Order TOrder>
    [[nodiscard]] constexpr TVec<3, TType> transformDirection(const TMat<4, 4, TType, TOrder>& inMatrix, const TVec<3, TType>& inDirection) {
        const TVec<4, TType> result = inMatrix * TVec<4, TType>{inDirection, 0};
        return {result.x, result.y, result.z};
    }
}
