#pragma once

#include "cppns/math/core/Mat.h"

/*
 * Quaternion rotations, similar to glm's quat.
 *
 * Components are stored and constructed as x, y, z, w, the layout glTF, Unity and GPU buffers use (glm's constructor
 * takes w first). A default constructed TQuaternion is the identity rotation rather than zero, since a zero quaternion
 * isn't a rotation.
 *
 * Rotations follow the right-hand rule and compose like TMat with column vectors: a * b applies b first, then a, and
 * q * v rotates v. q and -q are the same rotation. Functions that rotate assume a unit quaternion and don't
 * renormalize it each time; Math::normalize does that when needed.
 */

namespace Error::Math {
    CREATE_ERROR_TYPE(ZeroQuaternion, "Zero Quaternion", "Cannot invert a quaternion whose length is zero", Error::Runtime);
}

template <Is::FloatingPoint TType>
struct TQuaternion;

namespace Math {

    // Defined ahead of TQuaternion so its factories can use them

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType dot(const TQuaternion<TType>& inA, const TQuaternion<TType>& inB) {
        return inA.x * inB.x + inA.y * inB.y + inA.z * inB.z + inA.w * inB.w;
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType lengthSquared(const TQuaternion<TType>& inQuat) {
        return dot(inQuat, inQuat);
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType length(const TQuaternion<TType>& inQuat) {
        return sqrt(lengthSquared(inQuat));
    }

    // The unit quaternion for the same rotation. A zero quaternion isn't a rotation, so it becomes the identity.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TQuaternion<TType> normalize(const TQuaternion<TType>& inQuat) {
        const TType quatLength = length(inQuat);
        return quatLength > TType(0) ? inQuat / quatLength : TQuaternion<TType>();
    }

    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNormalized(const TQuaternion<TType>& inQuat, const TType inTolerance = tolerance<TType>) {
        return isNearlyEqual(lengthSquared(inQuat), TType(1), inTolerance);
    }
}

template <Is::FloatingPoint TType>
struct TQuaternion {

    using ValueType = TType;

    TType x{};
    TType y{};
    TType z{};
    TType w{1};

    /*
     * Construction
     */

    // The identity rotation
    constexpr TQuaternion() = default;

    // Each component, in storage order. Usually one of the factories below is what you want instead.
    template <Is::Arithmetic TX, Is::Arithmetic TY, Is::Arithmetic TZ, Is::Arithmetic TW>
    constexpr TQuaternion(const TX inX, const TY inY, const TZ inZ, const TW inW)
        : x(static_cast<TType>(inX)), y(static_cast<TType>(inY)), z(static_cast<TType>(inZ)), w(static_cast<TType>(inW)) {}

    // Converts the component type. Implicit only when nothing can be lost (TQuat to TQuatd), like TVec and TMat.
    template <Is::FloatingPoint TOtherType>
    requires (!std::is_same_v<TOtherType, TType>)
    constexpr explicit(!Math::LosslessConvertible<TOtherType, TType>) TQuaternion(const TQuaternion<TOtherType>& inOther)
        : x(static_cast<TType>(inOther.x)), y(static_cast<TType>(inOther.y)), z(static_cast<TType>(inOther.z)), w(static_cast<TType>(inOther.w)) {}

    [[nodiscard]] static constexpr TQuaternion identity() { return TQuaternion(); }

    // A rotation of inRadians around inAxis, counterclockwise when looking down the axis towards the origin.
    // inAxis doesn't need to be unit length. A zero axis has no direction to rotate around, so it gives the identity.
    [[nodiscard]] static constexpr TQuaternion fromAxisAngle(const TVec<3, TType>& inAxis, const TType inRadians) {
        const TType axisLength = Math::length(inAxis);
        if (axisLength == TType(0)) {
            return TQuaternion();
        }

        const TType halfAngle = inRadians / TType(2);
        const TType scale = Math::sin(halfAngle) / axisLength;
        return {inAxis.x * scale, inAxis.y * scale, inAxis.z * scale, Math::cos(halfAngle)};
    }

    // Rotates around X by inRadians.x, then around Y by inRadians.y, then around Z by inRadians.z, each around the
    // fixed axes. The same as fromAxisAngle(Z) * fromAxisAngle(Y) * fromAxisAngle(X). Math::toEuler is the inverse.
    [[nodiscard]] static constexpr TQuaternion fromEuler(const TVec<3, TType>& inRadians) {
        const TVec<3, TType> half = inRadians / TType(2);
        const TQuaternion aroundX(Math::sin(half.x), 0, 0, Math::cos(half.x));
        const TQuaternion aroundY(0, Math::sin(half.y), 0, Math::cos(half.y));
        const TQuaternion aroundZ(0, 0, Math::sin(half.z), Math::cos(half.z));
        return aroundZ * aroundY * aroundX;
    }

    // The shortest rotation that turns inFrom's direction into inTo's. Neither needs to be unit length. If either is
    // zero there's no direction to turn, so this is the identity. Opposite vectors give half a turn around an axis
    // perpendicular to inFrom.
    [[nodiscard]] static constexpr TQuaternion fromTo(const TVec<3, TType>& inFrom, const TVec<3, TType>& inTo) {
        const TType lengths = Math::sqrt(Math::lengthSquared(inFrom) * Math::lengthSquared(inTo));
        if (lengths == TType(0)) {
            return TQuaternion();
        }

        // (from x to, |from||to| + from . to) is the rotation by twice the angle between them, so normalizing it gives
        // the rotation by the angle itself. Its w is zero for opposite vectors, where the cross product is too.
        const TType halfAngleTerm = lengths + Math::dot(inFrom, inTo);
        if (halfAngleTerm <= TType(16) * std::numeric_limits<TType>::epsilon() * lengths) {
            // Any perpendicular axis works. Crossing with the world axis inFrom is least aligned with is never close
            // to zero.
            const TVec<3, TType> magnitude = Math::abs(inFrom);
            const TVec<3, TType> leastAligned = magnitude.x <= magnitude.y && magnitude.x <= magnitude.z ? TVec<3, TType>{1, 0, 0}
                : magnitude.y <= magnitude.z ? TVec<3, TType>{0, 1, 0}
                : TVec<3, TType>{0, 0, 1};
            const TVec<3, TType> axis = Math::normalize(Math::cross(inFrom, leastAligned));
            return {axis.x, axis.y, axis.z, 0};
        }

        const TVec<3, TType> axis = Math::cross(inFrom, inTo);
        return Math::normalize(TQuaternion(axis.x, axis.y, axis.z, halfAngleTerm));
    }

    // The rotation in a rotation matrix (orthonormal, with a determinant of 1), or the upper left 3x3 of a 4x4
    // transform without scale. Works from whichever of w, x, y or z is largest, so it never divides by a small value
    // (Shepperd's method).
    template <size_t TSize, Matrix::Order TOrder>
    requires (TSize == 3 || TSize == 4)
    [[nodiscard]] static constexpr TQuaternion fromMatrix(const TMat<TSize, TSize, TType, TOrder>& inMatrix) {
        const auto& m = inMatrix;
        const TType trace = m(0, 0) + m(1, 1) + m(2, 2);

        TQuaternion result;
        if (trace > TType(0)) {
            const TType scale = Math::sqrt(trace + TType(1)) * TType(2); // 4w
            result = {(m(2, 1) - m(1, 2)) / scale, (m(0, 2) - m(2, 0)) / scale, (m(1, 0) - m(0, 1)) / scale, scale / TType(4)};
        } else if (m(0, 0) > m(1, 1) && m(0, 0) > m(2, 2)) {
            const TType scale = Math::sqrt(TType(1) + m(0, 0) - m(1, 1) - m(2, 2)) * TType(2); // 4x
            result = {scale / TType(4), (m(0, 1) + m(1, 0)) / scale, (m(0, 2) + m(2, 0)) / scale, (m(2, 1) - m(1, 2)) / scale};
        } else if (m(1, 1) > m(2, 2)) {
            const TType scale = Math::sqrt(TType(1) + m(1, 1) - m(0, 0) - m(2, 2)) * TType(2); // 4y
            result = {(m(0, 1) + m(1, 0)) / scale, scale / TType(4), (m(1, 2) + m(2, 1)) / scale, (m(0, 2) - m(2, 0)) / scale};
        } else {
            const TType scale = Math::sqrt(TType(1) + m(2, 2) - m(0, 0) - m(1, 1)) * TType(2); // 4z
            result = {(m(0, 2) + m(2, 0)) / scale, (m(1, 2) + m(2, 1)) / scale, scale / TType(4), (m(1, 0) - m(0, 1)) / scale};
        }

        // A matrix that's only nearly orthonormal gives a quaternion that's only nearly unit length
        return Math::normalize(result);
    }

    /*
     * Rotation
     */

    // Composition: (a * b) * v == a * (b * v), so b is applied first
    [[nodiscard]] friend constexpr TQuaternion operator*(const TQuaternion& inA, const TQuaternion& inB) {
        return {
            inA.w * inB.x + inA.x * inB.w + inA.y * inB.z - inA.z * inB.y,
            inA.w * inB.y - inA.x * inB.z + inA.y * inB.w + inA.z * inB.x,
            inA.w * inB.z + inA.x * inB.y - inA.y * inB.x + inA.z * inB.w,
            inA.w * inB.w - inA.x * inB.x - inA.y * inB.y - inA.z * inB.z
        };
    }

    constexpr TQuaternion& operator*=(const TQuaternion& inOther) { return *this = *this * inOther; }

    // Rotates inVec. Assumes inQuat is unit length.
    [[nodiscard]] friend constexpr TVec<3, TType> operator*(const TQuaternion& inQuat, const TVec<3, TType>& inVec) {
        // q * v * conjugate(q) expanded: v + w * t + u x t, where u is the vector part and t = 2 (u x v)
        const TVec<3, TType> vectorPart{inQuat.x, inQuat.y, inQuat.z};
        const TVec<3, TType> twiceCross = TType(2) * Math::cross(vectorPart, inVec);
        return inVec + inQuat.w * twiceCross + Math::cross(vectorPart, twiceCross);
    }

    /*
     * Component-wise arithmetic, treating the quaternion as a 4D vector (used for interpolation and normalizing)
     */

    [[nodiscard]] constexpr TQuaternion operator+() const { return *this; }

    // The same rotation, with every component negated
    [[nodiscard]] constexpr TQuaternion operator-() const { return {-x, -y, -z, -w}; }

    constexpr TQuaternion& operator+=(const TQuaternion& inOther) {
        x += inOther.x;
        y += inOther.y;
        z += inOther.z;
        w += inOther.w;
        return *this;
    }

    constexpr TQuaternion& operator-=(const TQuaternion& inOther) {
        x -= inOther.x;
        y -= inOther.y;
        z -= inOther.z;
        w -= inOther.w;
        return *this;
    }

    constexpr TQuaternion& operator*=(const TType inValue) {
        x *= inValue;
        y *= inValue;
        z *= inValue;
        w *= inValue;
        return *this;
    }

    constexpr TQuaternion& operator/=(const TType inValue) {
        x /= inValue;
        y /= inValue;
        z /= inValue;
        w /= inValue;
        return *this;
    }

    [[nodiscard]] friend constexpr TQuaternion operator+(TQuaternion inA, const TQuaternion& inB) { return inA += inB; }
    [[nodiscard]] friend constexpr TQuaternion operator-(TQuaternion inA, const TQuaternion& inB) { return inA -= inB; }
    [[nodiscard]] friend constexpr TQuaternion operator*(TQuaternion inA, const TType inB) { return inA *= inB; }
    [[nodiscard]] friend constexpr TQuaternion operator*(const TType inA, TQuaternion inB) { return inB *= inA; }
    [[nodiscard]] friend constexpr TQuaternion operator/(TQuaternion inA, const TType inB) { return inA /= inB; }

    // Exact comparison of components. Use Math::isNearlyEqual for floating point results, and Math::isSameRotation to
    // also treat q and -q as equal.
    [[nodiscard]] friend constexpr bool operator==(const TQuaternion& inA, const TQuaternion& inB) {
        return inA.x == inB.x && inA.y == inB.y && inA.z == inB.z && inA.w == inB.w;
    }
};

using TQuat = TQuaternion<float>;
using TQuatd = TQuaternion<double>;

namespace Math {

    // The opposite rotation of a unit quaternion. Cheaper than inverse, which also handles other lengths.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TQuaternion<TType> conjugate(const TQuaternion<TType>& inQuat) {
        return {-inQuat.x, -inQuat.y, -inQuat.z, inQuat.w};
    }

    // inQuat * inverse(inQuat) is the identity for any non-zero quaternion. Throws Error::Math::ZeroQuaternion for zero.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TQuaternion<TType> inverse(const TQuaternion<TType>& inQuat) {
        const TType quatLengthSquared = lengthSquared(inQuat);
        if (quatLengthSquared == TType(0)) {
            throw Error::Math::ZeroQuaternion();
        }
        return conjugate(inQuat) / quatLengthSquared;
    }

    // How far inQuat rotates, in [0, pi]. A rotation past half a turn is the shorter rotation the other way.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType angle(const TQuaternion<TType>& inQuat) {
        const TType vectorLength = sqrt(square(inQuat.x) + square(inQuat.y) + square(inQuat.z));
        // atan2 stays accurate for small angles, where acos(w) would not
        return TType(2) * atan2(vectorLength, abs(inQuat.w));
    }

    // The unit axis inQuat rotates around, matching angle(). A rotation of zero has no axis, so +Z is returned like glm.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TVec<3, TType> axis(const TQuaternion<TType>& inQuat) {
        const TType vectorLength = sqrt(square(inQuat.x) + square(inQuat.y) + square(inQuat.z));
        if (vectorLength == TType(0)) {
            return {0, 0, 1};
        }

        // angle() measures from |w|, so a negative w means the rotation goes the other way around the axis
        const TType scale = (inQuat.w < TType(0) ? TType(-1) : TType(1)) / vectorLength;
        return {inQuat.x * scale, inQuat.y * scale, inQuat.z * scale};
    }

    // Normalized linear interpolation, the shorter way round. Cheaper than slerp, but doesn't move at a constant speed.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TQuaternion<TType> nlerp(const TQuaternion<TType>& inA, const TQuaternion<TType>& inB, const TType inT) {
        const TQuaternion<TType> target = dot(inA, inB) < TType(0) ? -inB : inB;
        return normalize(inA * (TType(1) - inT) + target * inT);
    }

    // Spherical linear interpolation: the shorter way round at a constant angular speed. Returns exactly inA at
    // inT = 0, and inB's rotation at inT = 1 (as -inB when that's the shorter way, which is the same rotation).
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TQuaternion<TType> slerp(const TQuaternion<TType>& inA, const TQuaternion<TType>& inB, const TType inT) {
        const TQuaternion<TType> target = dot(inA, inB) < TType(0) ? -inB : inB;

        // The angle between them as 4D vectors. atan2 stays accurate when they're close, where acos(dot) would not.
        const TType theta = TType(2) * atan2(length(inA - target), length(inA + target));
        const TType sinTheta = sin(theta);

        // The same rotation, or close enough that dividing by sin(theta) would lose accuracy, and nlerp is as good
        if (sinTheta <= std::numeric_limits<TType>::epsilon()) {
            return nlerp(inA, target, inT);
        }

        return inA * (sin((TType(1) - inT) * theta) / sinTheta) + target * (sin(inT * theta) / sinTheta);
    }

    // The inverse of TQuaternion::fromEuler: (rotation around X, Y, Z) in radians, with X and Z in [-pi, pi] and Y in
    // [-pi/2, pi/2]. At Y = +-pi/2 (gimbal lock) only X - Z or X + Z can be recovered, so X is 0 and Z holds the rest.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr TVec<3, TType> toEuler(const TQuaternion<TType>& inQuat) {
        const auto& q = inQuat;

        // fromEuler expands to
        //   w + y = (cos(Y/2) + sin(Y/2)) * cos((Z - X)/2),   z - x = (cos(Y/2) + sin(Y/2)) * sin((Z - X)/2)
        //   w - y = (cos(Y/2) - sin(Y/2)) * cos((Z + X)/2),   z + x = (cos(Y/2) - sin(Y/2)) * sin((Z + X)/2)
        // Reading the angles back from these sums avoids the cancellation that the usual formulas based on matrix
        // elements suffer close to gimbal lock (Bernardes & Viollet's method). Also works for non-unit quaternions.
        const TType sumScale = sqrt(square(q.w + q.y) + square(q.z - q.x));        // cos(Y/2) + sin(Y/2)
        const TType differenceScale = sqrt(square(q.w - q.y) + square(q.z + q.x)); // cos(Y/2) - sin(Y/2)
        TType halfDifference = atan2(q.z - q.x, q.w + q.y);                         // (Z - X) / 2
        TType halfSum = atan2(q.z + q.x, q.w - q.y);                                // (Z + X) / 2

        // At gimbal lock one pair is zero and its angle is meaningless, so take X as 0
        constexpr TType lockTolerance = TType(4) * std::numeric_limits<TType>::epsilon();
        if (differenceScale <= lockTolerance * sumScale) {
            halfSum = halfDifference;
        } else if (sumScale <= lockTolerance * differenceScale) {
            halfDifference = halfSum;
        }

        // -q gives the same rotation with both half angles shifted by pi, so wrap back into [-pi, pi]
        const auto wrap = [](const TType inAngle) {
            return inAngle > Constants::pi<TType> ? inAngle - Constants::tau<TType> : inAngle < -Constants::pi<TType> ? inAngle + Constants::tau<TType> : inAngle;
        };

        return {
            wrap(halfSum - halfDifference),
            TType(2) * atan2(sumScale, differenceScale) - Constants::pi<TType> / TType(2),
            wrap(halfSum + halfDifference)
        };
    }

    template <Matrix::Order TOrder = Matrix::Order::RowMajor, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<3, 3, TType, TOrder> toMat3(const TQuaternion<TType>& inQuat) {
        const auto& q = inQuat;
        return {
            TType(1) - TType(2) * (q.y * q.y + q.z * q.z), TType(2) * (q.x * q.y - q.w * q.z), TType(2) * (q.x * q.z + q.w * q.y),
            TType(2) * (q.x * q.y + q.w * q.z), TType(1) - TType(2) * (q.x * q.x + q.z * q.z), TType(2) * (q.y * q.z - q.w * q.x),
            TType(2) * (q.x * q.z - q.w * q.y), TType(2) * (q.y * q.z + q.w * q.x), TType(1) - TType(2) * (q.x * q.x + q.y * q.y)
        };
    }

    // The rotation as a 4x4 transform, with no translation
    template <Matrix::Order TOrder = Matrix::Order::RowMajor, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TMat<4, 4, TType, TOrder> toMat4(const TQuaternion<TType>& inQuat) {
        const TMat<3, 3, TType, TOrder> rotation = toMat3<TOrder>(inQuat);
        TMat<4, 4, TType, TOrder> result = TMat<4, 4, TType, TOrder>::identity();
        for (size_t row = 0; row < 3; ++row) {
            for (size_t column = 0; column < 3; ++column) {
                result(row, column) = rotation(row, column);
            }
        }
        return result;
    }

    // Component-wise comparison. q and -q are the same rotation but not nearly equal; see isSameRotation.
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNearlyEqual(const TQuaternion<TType>& inA, const TQuaternion<TType>& inB, const TType inTolerance = tolerance<TType>) {
        return isNearlyEqual(inA.x, inB.x, inTolerance) && isNearlyEqual(inA.y, inB.y, inTolerance)
            && isNearlyEqual(inA.z, inB.z, inTolerance) && isNearlyEqual(inA.w, inB.w, inTolerance);
    }

    // Whether inA and inB rotate (nearly) the same way, treating q and -q as equal
    template <Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isSameRotation(const TQuaternion<TType>& inA, const TQuaternion<TType>& inB, const TType inTolerance = tolerance<TType>) {
        return isNearlyEqual(inA, inB, inTolerance) || isNearlyEqual(inA, -inB, inTolerance);
    }
}
