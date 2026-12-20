#pragma once

#include <utility>

#include "cppns/math/core/Math.h"

/*
 * Fixed size math vector, similar to glm's vec. Sizes 1-4 have named components (v.x, v.y, v.z, v.w), larger sizes
 * are only reachable through operator[]. Components default to zero.
 */

// Holds the components of a TVec. Specialized below so small vectors get named members.
template <size_t TSize, Is::Arithmetic TType>
struct TVecStorage {
protected:
    TType mData[TSize]{};

    [[nodiscard]] constexpr TType& component(const size_t inIndex) { return mData[inIndex]; }
    [[nodiscard]] constexpr const TType& component(const size_t inIndex) const { return mData[inIndex]; }
};

template <Is::Arithmetic TType>
struct TVecStorage<1, TType> {
    union {
        TType x{};
        TType r;
        TType u;
    };

protected:
    [[nodiscard]] constexpr TType& component(size_t) { return x; }
    [[nodiscard]] constexpr const TType& component(size_t) const { return x; }
};

template <Is::Arithmetic TType>
struct TVecStorage<2, TType> {
    union {
        TType x{};
        TType r;
        TType u;
    };

    union {
        TType y{};
        TType g;
        TType v;
    };

protected:
    [[nodiscard]] constexpr TType& component(const size_t inIndex) { return inIndex == 0 ? x : y; }
    [[nodiscard]] constexpr const TType& component(const size_t inIndex) const { return inIndex == 0 ? x : y; }
};

template <Is::Arithmetic TType>
struct TVecStorage<3, TType> {
    union {
        TType x{};
        TType r;
        TType u;
    };

    union {
        TType y{};
        TType g;
        TType v;
    };

    union {
        TType z{};
        TType b;
    };

protected:
    [[nodiscard]] constexpr TType& component(const size_t inIndex) {
        switch (inIndex) {
            case 0: return x;
            case 1: return y;
            default: return z;
        }
    }

    [[nodiscard]] constexpr const TType& component(const size_t inIndex) const {
        switch (inIndex) {
            case 0: return x;
            case 1: return y;
            default: return z;
        }
    }
};

template <Is::Arithmetic TType>
struct TVecStorage<4, TType> {
    union {
        TType x{};
        TType r;
        TType u;
    };

    union {
        TType y{};
        TType g;
        TType v;
    };

    union {
        TType z{};
        TType b;
    };

    union {
        TType w{};
        TType a;
    };

protected:
    [[nodiscard]] constexpr TType& component(const size_t inIndex) {
        switch (inIndex) {
            case 0: return x;
            case 1: return y;
            case 2: return z;
            default: return w;
        }
    }

    [[nodiscard]] constexpr const TType& component(const size_t inIndex) const {
        switch (inIndex) {
            case 0: return x;
            case 1: return y;
            case 2: return z;
            default: return w;
        }
    }
};

// A string literal that can be used as a template argument, e.g. vec.swizzle<"xyz">()
template <size_t TLength>
struct TSwizzleMask {
    // TLength includes the null terminator
    char mLetters[TLength]{};

    constexpr TSwizzleMask(const char (&inLetters)[TLength]) {
        for (size_t i = 0; i < TLength; ++i) {
            mLetters[i] = inLetters[i];
        }
    }
};

namespace Vec::Swizzle {

    inline constexpr size_t invalidIndex = static_cast<size_t>(-1);

    // The component a swizzle letter refers to: x/r/u = 0, y/g/v = 1, z/b = 2, w/a = 3
    [[nodiscard]] constexpr size_t getIndex(const char inLetter) {
        switch (inLetter) {
            case 'x': case 'r': case 'u': return 0;
            case 'y': case 'g': case 'v': return 1;
            case 'z': case 'b': return 2;
            case 'w': case 'a': return 3;
            default: return invalidIndex;
        }
    }

    // A mask needs at least two letters, and every letter must exist in a vector with inSize components
    template <size_t TLength>
    [[nodiscard]] constexpr bool isValid(const TSwizzleMask<TLength>& inMask, const size_t inSize) {
        if (TLength < 3) {
            return false;
        }
        for (size_t i = 0; i < TLength - 1; ++i) {
            if (getIndex(inMask.mLetters[i]) >= inSize) {
                return false;
            }
        }
        return true;
    }
}

template <size_t TSize, Is::Arithmetic TType>
requires (TSize > 0)
struct TVec : TVecStorage<TSize, TType> {

    using ValueType = TType;

    [[nodiscard]] static constexpr size_t getSize() { return TSize; }

    /*
     * Construction
     */

    // All components zero
    constexpr TVec() = default;

    // Every component set to inValue
    constexpr explicit TVec(const TType inValue) {
        for (size_t i = 0; i < TSize; ++i) {
            this->component(i) = inValue;
        }
    }

    // One value per component, e.g. TVec3{1, 2, 3}
    template <Is::Arithmetic... TArgs>
    requires (TSize > 1 && sizeof...(TArgs) == TSize)
    constexpr TVec(const TArgs... inComponents) {
        size_t index = 0;
        ((this->component(index++) = static_cast<TType>(inComponents)), ...);
    }

    // A smaller vector followed by the remaining components, e.g. TVec4{someVec3, 1}
    template <size_t TOtherSize, Is::Arithmetic TOtherType, Is::Arithmetic... TArgs>
    requires (sizeof...(TArgs) > 0 && TOtherSize + sizeof...(TArgs) == TSize)
    constexpr TVec(const TVec<TOtherSize, TOtherType>& inVec, const TArgs... inRest) {
        size_t index = 0;
        for (; index < TOtherSize; ++index) {
            this->component(index) = static_cast<TType>(inVec[index]);
        }
        ((this->component(index++) = static_cast<TType>(inRest)), ...);
    }

    // Converts from another component type and/or truncates a larger vector, e.g. TVec3(someVec4). Only implicit for a
    // vector of the same size whose components widen without loss (TVec3 to TVec3d). Narrowing components (TVec3d to
    // TVec3) and dropping components (TVec4 to TVec3) always need an explicit conversion.
    template <size_t TOtherSize, Is::Arithmetic TOtherType>
    requires (TOtherSize >= TSize && (TOtherSize != TSize || !std::is_same_v<TOtherType, TType>))
    constexpr explicit(TOtherSize != TSize || !Math::LosslessConvertible<TOtherType, TType>) TVec(const TVec<TOtherSize, TOtherType>& inOther) {
        for (size_t i = 0; i < TSize; ++i) {
            this->component(i) = static_cast<TType>(inOther[i]);
        }
    }

    /*
     * Access
     */

    [[nodiscard]] constexpr TType& operator[](const size_t inIndex) {
        if (inIndex >= TSize) {
            throw Error::Math::IndexOutOfRange(inIndex, TSize);
        }
        return this->component(inIndex);
    }

    [[nodiscard]] constexpr const TType& operator[](const size_t inIndex) const {
        if (inIndex >= TSize) {
            throw Error::Math::IndexOutOfRange(inIndex, TSize);
        }
        return this->component(inIndex);
    }

    /*
     * Swizzling. Returns a new vector, so the result can't be assigned to. Components can repeat and the result can be
     * any size of two or more (a single component is just v.x).
     */

    // By index, e.g. TVec3{1, 2, 3}.swizzle<2, 1, 0>() is TVec3{3, 2, 1}
    template <size_t... TIndices>
    requires (sizeof...(TIndices) > 1 && ((TIndices < TSize) && ...))
    [[nodiscard]] constexpr TVec<sizeof...(TIndices), TType> swizzle() const {
        return TVec<sizeof...(TIndices), TType>{this->component(TIndices)...};
    }

    // By letter, e.g. TVec3{1, 2, 3}.swizzle<"zyx">() is TVec3{3, 2, 1}. Letters are xyzw, rgba or uv and can be mixed.
    template <TSwizzleMask TLetters>
    requires (Vec::Swizzle::isValid(TLetters, TSize))
    [[nodiscard]] constexpr auto swizzle() const {
        return swizzleByLetters<TLetters>(std::make_index_sequence<sizeof(TLetters.mLetters) - 1>{});
    }

    /*
     * Component-wise arithmetic
     */

    [[nodiscard]] constexpr TVec operator+() const { return *this; }

    [[nodiscard]] constexpr TVec operator-() const requires std::is_signed_v<TType> {
        TVec result;
        for (size_t i = 0; i < TSize; ++i) {
            result.component(i) = static_cast<TType>(-this->component(i));
        }
        return result;
    }

    constexpr TVec& operator+=(const TVec& inOther) { return applyEach(inOther, [](const TType inA, const TType inB) { return inA + inB; }); }
    constexpr TVec& operator-=(const TVec& inOther) { return applyEach(inOther, [](const TType inA, const TType inB) { return inA - inB; }); }
    constexpr TVec& operator*=(const TVec& inOther) { return applyEach(inOther, [](const TType inA, const TType inB) { return inA * inB; }); }
    constexpr TVec& operator/=(const TVec& inOther) { return applyEach(inOther, [](const TType inA, const TType inB) { return inA / inB; }); }

    constexpr TVec& operator+=(const TType inValue) { return *this += TVec(inValue); }
    constexpr TVec& operator-=(const TType inValue) { return *this -= TVec(inValue); }
    constexpr TVec& operator*=(const TType inValue) { return *this *= TVec(inValue); }
    constexpr TVec& operator/=(const TType inValue) { return *this /= TVec(inValue); }

    // Hidden friends, so a scalar like 2 still converts to TType (TVec3 * 2 works)
    [[nodiscard]] friend constexpr TVec operator+(TVec inA, const TVec& inB) { return inA += inB; }
    [[nodiscard]] friend constexpr TVec operator-(TVec inA, const TVec& inB) { return inA -= inB; }
    [[nodiscard]] friend constexpr TVec operator*(TVec inA, const TVec& inB) { return inA *= inB; }
    [[nodiscard]] friend constexpr TVec operator/(TVec inA, const TVec& inB) { return inA /= inB; }

    [[nodiscard]] friend constexpr TVec operator+(TVec inA, const TType inB) { return inA += inB; }
    [[nodiscard]] friend constexpr TVec operator-(TVec inA, const TType inB) { return inA -= inB; }
    [[nodiscard]] friend constexpr TVec operator*(TVec inA, const TType inB) { return inA *= inB; }
    [[nodiscard]] friend constexpr TVec operator/(TVec inA, const TType inB) { return inA /= inB; }

    [[nodiscard]] friend constexpr TVec operator+(const TType inA, const TVec& inB) { return TVec(inA) += inB; }
    [[nodiscard]] friend constexpr TVec operator-(const TType inA, const TVec& inB) { return TVec(inA) -= inB; }
    [[nodiscard]] friend constexpr TVec operator*(const TType inA, const TVec& inB) { return TVec(inA) *= inB; }
    [[nodiscard]] friend constexpr TVec operator/(const TType inA, const TVec& inB) { return TVec(inA) /= inB; }

    // Exact comparison, use Math::isNearlyEqual for floating point results
    [[nodiscard]] friend constexpr bool operator==(const TVec& inA, const TVec& inB) {
        for (size_t i = 0; i < TSize; ++i) {
            if (inA.component(i) != inB.component(i)) {
                return false;
            }
        }
        return true;
    }

private:
    // Turns each letter of the mask into its component index and forwards to the index version of swizzle
    template <TSwizzleMask TLetters, size_t... TPositions>
    [[nodiscard]] constexpr auto swizzleByLetters(std::index_sequence<TPositions...>) const {
        return swizzle<Vec::Swizzle::getIndex(TLetters.mLetters[TPositions])...>();
    }

    // Applies inOperation to each pair of components, storing the result in this vector
    template <typename TOperation>
    constexpr TVec& applyEach(const TVec& inOther, const TOperation inOperation) {
        for (size_t i = 0; i < TSize; ++i) {
            this->component(i) = static_cast<TType>(inOperation(this->component(i), inOther.component(i)));
        }
        return *this;
    }
};

// TVec{1.f, 2.f, 3.f} deduces TVec<3, float>
template <Is::Arithmetic... TArgs>
requires (sizeof...(TArgs) > 1)
TVec(TArgs...) -> TVec<sizeof...(TArgs), std::common_type_t<TArgs...>>;

using TVec2 = TVec<2, float>;
using TVec3 = TVec<3, float>;
using TVec4 = TVec<4, float>;

using TVec2d = TVec<2, double>;
using TVec3d = TVec<3, double>;
using TVec4d = TVec<4, double>;

using TVec2i = TVec<2, int32>;
using TVec3i = TVec<3, int32>;
using TVec4i = TVec<4, int32>;

using TVec2u = TVec<2, uint32>;
using TVec3u = TVec<3, uint32>;
using TVec4u = TVec<4, uint32>;

namespace Math {

    /*
     * Geometric
     */

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TType dot(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB) {
        TType result{};
        for (size_t i = 0; i < TSize; ++i) {
            result = static_cast<TType>(result + inA[i] * inB[i]);
        }
        return result;
    }

    template <Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<3, TType> cross(const TVec<3, TType>& inA, const TVec<3, TType>& inB) {
        return {
            inA.y * inB.z - inA.z * inB.y,
            inA.z * inB.x - inA.x * inB.z,
            inA.x * inB.y - inA.y * inB.x
        };
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TType lengthSquared(const TVec<TSize, TType>& inVec) {
        return dot(inVec, inVec);
    }

    namespace Internal {
        // Computed once per type rather than on every constant-evaluated call to length
        template <Is::FloatingPoint TType>
        inline constexpr TType sqrtMax = sqrt(Limits::max<TType>);

        template <Is::FloatingPoint TType>
        inline constexpr TType sqrtMin = sqrt(Limits::min<TType>);
    }

    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType length(const TVec<TSize, TType>& inVec) {
        // Checked before any squaring: constant evaluation rejects arithmetic that overflows (GCC) or produces NaN
        // (Clang), so a NaN or infinite component has to return without doing any
        TType largest = TType(0);
        for (size_t i = 0; i < TSize; ++i) {
            const TType component = abs(inVec[i]);
            if (isNaN(component)) {
                return component;
            }
            largest = max(largest, component);
        }
        if (isInfinity(largest)) {
            return largest;
        }

        // The sum of squares can overflow to infinity once the largest component passes sqrt(max) / TSize, and
        // underflows to 0 (or loses precision) below sqrt(min). Outside that range, dividing by the largest component
        // first keeps the squares in [0, TSize].
        if (largest > Internal::sqrtMax<TType> / static_cast<TType>(TSize) || (largest < Internal::sqrtMin<TType> && largest > TType(0))) {
            return largest * sqrt(lengthSquared(inVec / largest));
        }

        return sqrt(lengthSquared(inVec));
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TType distanceSquared(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB) {
        return lengthSquared(inB - inA);
    }

    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TType distance(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB) {
        return length(inB - inA);
    }

    // Returns a unit length vector in the same direction. A zero vector is returned unchanged rather than becoming NaN.
    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TVec<TSize, TType> normalize(const TVec<TSize, TType>& inVec) {
        const TType vecLength = length(inVec);
        return vecLength > TType(0) ? inVec / vecLength : inVec;
    }

    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNormalized(const TVec<TSize, TType>& inVec, const TType inTolerance = tolerance<TType>) {
        return isNearlyEqual(lengthSquared(inVec), TType(1), inTolerance);
    }

    // Reflects inIncident off a surface with the unit length normal inNormal
    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TVec<TSize, TType> reflect(const TVec<TSize, TType>& inIncident, const TVec<TSize, TType>& inNormal) {
        return inIncident - TType(2) * dot(inNormal, inIncident) * inNormal;
    }

    /*
     * Component-wise versions of the scalar helpers
     */

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<TSize, TType> abs(const TVec<TSize, TType>& inVec) {
        TVec<TSize, TType> result;
        for (size_t i = 0; i < TSize; ++i) {
            result[i] = abs(inVec[i]);
        }
        return result;
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<TSize, TType> min(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB) {
        TVec<TSize, TType> result;
        for (size_t i = 0; i < TSize; ++i) {
            result[i] = min(inA[i], inB[i]);
        }
        return result;
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<TSize, TType> max(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB) {
        TVec<TSize, TType> result;
        for (size_t i = 0; i < TSize; ++i) {
            result[i] = max(inA[i], inB[i]);
        }
        return result;
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<TSize, TType> clamp(const TVec<TSize, TType>& inVec, const TVec<TSize, TType>& inMin, const TVec<TSize, TType>& inMax) {
        return min(max(inVec, inMin), inMax);
    }

    template <size_t TSize, Is::Arithmetic TType>
    [[nodiscard]] constexpr TVec<TSize, TType> clamp(const TVec<TSize, TType>& inVec, const TType inMin, const TType inMax) {
        return clamp(inVec, TVec<TSize, TType>(inMin), TVec<TSize, TType>(inMax));
    }

    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr TVec<TSize, TType> lerp(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB, const TType inT) {
        return inA * (TType(1) - inT) + inB * inT;
    }

    template <size_t TSize, Is::FloatingPoint TType>
    [[nodiscard]] constexpr bool isNearlyEqual(const TVec<TSize, TType>& inA, const TVec<TSize, TType>& inB, const TType inTolerance = tolerance<TType>) {
        for (size_t i = 0; i < TSize; ++i) {
            if (!isNearlyEqual(inA[i], inB[i], inTolerance)) {
                return false;
            }
        }
        return true;
    }
}
