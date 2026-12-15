#pragma once

#include "cppns/math/core/Vec.h"

/*
 * Fixed size math matrix, similar to glm's mat, with a choice of memory order.
 *
 * TMat<TRows, TCols> follows the maths convention of rows x columns (glm's matCxR is the other way around).
 * The memory order only changes how elements are stored, which matters for data() and handing matrices to other
 * APIs. Every TMat API (construction, m(row, column), getRow, multiplication, ...) means the same thing in either
 * order, so code reads identically no matter which one a matrix uses.
 *
 * Vectors are treated as columns when multiplied on the right (m * v) and as rows when multiplied on the left (v * m).
 */

namespace Error::Math {
    CREATE_ERROR_TYPE(SingularMatrix, "Singular Matrix", "Cannot invert a matrix whose determinant is zero", Error::Runtime);
}

namespace Math {
    // How a TMat lays out its elements in memory
    enum class MatrixOrder : uint8 {
        // Each row is contiguous, like a C 2D array
        RowMajor,
        // Each column is contiguous, which is what GLSL, OpenGL, Vulkan and glm expect
        ColumnMajor
    };
}

template <size_t TRows, size_t TCols, Is::Arithmetic TType, Math::MatrixOrder TOrder = Math::MatrixOrder::RowMajor>
requires (TRows > 0 && TCols > 0)
struct TMat {

    using ValueType = TType;

    [[nodiscard]] static constexpr size_t rows() { return TRows; }
    [[nodiscard]] static constexpr size_t columns() { return TCols; }
    [[nodiscard]] static constexpr Math::MatrixOrder order() { return TOrder; }

    /*
     * Construction
     */

    // All elements zero
    constexpr TMat() = default;

    // inDiagonal along the diagonal and zero elsewhere, so TMat4(1) is the identity like glm's mat4(1)
    constexpr explicit TMat(const TType inDiagonal) {
        for (size_t i = 0; i < Math::min(TRows, TCols); ++i) {
            m_Data[index(i, i)] = inDiagonal;
        }
    }

    // Every element, always written row by row regardless of TOrder, so a literal reads like the matrix on paper:
    //   TMat2{1, 2,
    //         3, 4}
    template <Is::Arithmetic... TArgs>
    requires (TRows * TCols > 1 && sizeof...(TArgs) == TRows * TCols)
    constexpr TMat(const TArgs... inElements) {
        size_t element = 0;
        ((m_Data[index(element / TCols, element % TCols)] = static_cast<TType>(inElements), ++element), ...);
    }

    // Converts the element type and/or memory order, keeping the same logical matrix
    template <Is::Arithmetic TOtherType, Math::MatrixOrder TOtherOrder>
    requires (!std::is_same_v<TOtherType, TType> || TOtherOrder != TOrder)
    constexpr explicit TMat(const TMat<TRows, TCols, TOtherType, TOtherOrder>& inOther) {
        for (size_t row = 0; row < TRows; ++row) {
            for (size_t column = 0; column < TCols; ++column) {
                m_Data[index(row, column)] = static_cast<TType>(inOther(row, column));
            }
        }
    }

    template <std::same_as<TVec<TCols, TType>>... TRowVecs>
    requires (sizeof...(TRowVecs) == TRows)
    [[nodiscard]] static constexpr TMat fromRows(const TRowVecs&... inRows) {
        TMat result;
        size_t row = 0;
        (result.setRow(row++, inRows), ...);
        return result;
    }

    template <std::same_as<TVec<TRows, TType>>... TColumnVecs>
    requires (sizeof...(TColumnVecs) == TCols)
    [[nodiscard]] static constexpr TMat fromColumns(const TColumnVecs&... inColumns) {
        TMat result;
        size_t column = 0;
        (result.setColumn(column++, inColumns), ...);
        return result;
    }

    [[nodiscard]] static constexpr TMat identity() requires (TRows == TCols) {
        return TMat(TType(1));
    }

    /*
     * Access
     */

    [[nodiscard]] constexpr TType& operator()(const size_t inRow, const size_t inColumn) {
        checkBounds(inRow, inColumn);
        return m_Data[index(inRow, inColumn)];
    }

    [[nodiscard]] constexpr const TType& operator()(const size_t inRow, const size_t inColumn) const {
        checkBounds(inRow, inColumn);
        return m_Data[index(inRow, inColumn)];
    }

#if USING_CXX23 && defined(__cpp_multidimensional_subscript)
    // m[row, column], the same as m(row, column)
    [[nodiscard]] constexpr TType& operator[](const size_t inRow, const size_t inColumn) { return (*this)(inRow, inColumn); }
    [[nodiscard]] constexpr const TType& operator[](const size_t inRow, const size_t inColumn) const { return (*this)(inRow, inColumn); }
#endif

    [[nodiscard]] constexpr TVec<TCols, TType> getRow(const size_t inRow) const {
        TVec<TCols, TType> result;
        for (size_t column = 0; column < TCols; ++column) {
            result[column] = (*this)(inRow, column);
        }
        return result;
    }

    [[nodiscard]] constexpr TVec<TRows, TType> getColumn(const size_t inColumn) const {
        TVec<TRows, TType> result;
        for (size_t row = 0; row < TRows; ++row) {
            result[row] = (*this)(row, inColumn);
        }
        return result;
    }

    constexpr void setRow(const size_t inRow, const TVec<TCols, TType>& inValues) {
        for (size_t column = 0; column < TCols; ++column) {
            (*this)(inRow, column) = inValues[column];
        }
    }

    constexpr void setColumn(const size_t inColumn, const TVec<TRows, TType>& inValues) {
        for (size_t row = 0; row < TRows; ++row) {
            (*this)(row, inColumn) = inValues[row];
        }
    }

    // The elements in TOrder, for handing to other APIs (e.g. glUniformMatrix4fv wants column-major)
    [[nodiscard]] constexpr TType* data() { return m_Data; }
    [[nodiscard]] constexpr const TType* data() const { return m_Data; }

    /*
     * Element-wise arithmetic. Matrix products are the free operator* below.
     */

    [[nodiscard]] constexpr TMat operator+() const { return *this; }

    [[nodiscard]] constexpr TMat operator-() const requires std::is_signed_v<TType> {
        TMat result;
        for (size_t i = 0; i < TRows * TCols; ++i) {
            result.m_Data[i] = static_cast<TType>(-m_Data[i]);
        }
        return result;
    }

    constexpr TMat& operator+=(const TMat& inOther) {
        for (size_t i = 0; i < TRows * TCols; ++i) {
            m_Data[i] = static_cast<TType>(m_Data[i] + inOther.m_Data[i]);
        }
        return *this;
    }

    constexpr TMat& operator-=(const TMat& inOther) {
        for (size_t i = 0; i < TRows * TCols; ++i) {
            m_Data[i] = static_cast<TType>(m_Data[i] - inOther.m_Data[i]);
        }
        return *this;
    }

    constexpr TMat& operator*=(const TType inValue) {
        for (size_t i = 0; i < TRows * TCols; ++i) {
            m_Data[i] = static_cast<TType>(m_Data[i] * inValue);
        }
        return *this;
    }

    constexpr TMat& operator/=(const TType inValue) {
        for (size_t i = 0; i < TRows * TCols; ++i) {
            m_Data[i] = static_cast<TType>(m_Data[i] / inValue);
        }
        return *this;
    }

    // Matrix product, only possible in place for square matrices
    constexpr TMat& operator*=(const TMat& inOther) requires (TRows == TCols) {
        return *this = *this * inOther;
    }

    [[nodiscard]] friend constexpr TMat operator+(TMat inA, const TMat& inB) { return inA += inB; }
    [[nodiscard]] friend constexpr TMat operator-(TMat inA, const TMat& inB) { return inA -= inB; }
    [[nodiscard]] friend constexpr TMat operator*(TMat inA, const TType inB) { return inA *= inB; }
    [[nodiscard]] friend constexpr TMat operator*(const TType inA, TMat inB) { return inB *= inA; }
    [[nodiscard]] friend constexpr TMat operator/(TMat inA, const TType inB) { return inA /= inB; }

    // Exact comparison, use Math::isNearlyEqual for floating point results. Convert one side first to compare
    // matrices with different orders.
    [[nodiscard]] friend constexpr bool operator==(const TMat& inA, const TMat& inB) {
        for (size_t i = 0; i < TRows * TCols; ++i) {
            if (inA.m_Data[i] != inB.m_Data[i]) {
                return false;
            }
        }
        return true;
    }

private:
    [[nodiscard]] static constexpr size_t index(const size_t inRow, const size_t inColumn) {
        if constexpr (TOrder == Math::MatrixOrder::RowMajor) {
            return inRow * TCols + inColumn;
        } else {
            return inColumn * TRows + inRow;
        }
    }

    static constexpr void checkBounds(const size_t inRow, const size_t inColumn) {
        if (inRow >= TRows) {
            throw Error::Math::IndexOutOfRange(inRow, TRows);
        }
        if (inColumn >= TCols) {
            throw Error::Math::IndexOutOfRange(inColumn, TCols);
        }
    }

    TType m_Data[TRows * TCols]{};
};

/*
 * Products. Mixed memory orders are allowed; the result uses the left operand's order.
 */

template <size_t TRows, size_t TShared, size_t TCols, Is::Arithmetic TType, Math::MatrixOrder TOrder, Math::MatrixOrder TOtherOrder>
[[nodiscard]] constexpr TMat<TRows, TCols, TType, TOrder> operator*(const TMat<TRows, TShared, TType, TOrder>& inA, const TMat<TShared, TCols, TType, TOtherOrder>& inB) {
    TMat<TRows, TCols, TType, TOrder> result;
    for (size_t row = 0; row < TRows; ++row) {
        for (size_t column = 0; column < TCols; ++column) {
            TType sum{};
            for (size_t i = 0; i < TShared; ++i) {
                sum = static_cast<TType>(sum + inA(row, i) * inB(i, column));
            }
            result(row, column) = sum;
        }
    }
    return result;
}

// inVec as a column vector
template <size_t TRows, size_t TCols, Is::Arithmetic TType, Math::MatrixOrder TOrder>
[[nodiscard]] constexpr TVec<TRows, TType> operator*(const TMat<TRows, TCols, TType, TOrder>& inMat, const TVec<TCols, TType>& inVec) {
    TVec<TRows, TType> result;
    for (size_t row = 0; row < TRows; ++row) {
        TType sum{};
        for (size_t column = 0; column < TCols; ++column) {
            sum = static_cast<TType>(sum + inMat(row, column) * inVec[column]);
        }
        result[row] = sum;
    }
    return result;
}

// inVec as a row vector
template <size_t TRows, size_t TCols, Is::Arithmetic TType, Math::MatrixOrder TOrder>
[[nodiscard]] constexpr TVec<TCols, TType> operator*(const TVec<TRows, TType>& inVec, const TMat<TRows, TCols, TType, TOrder>& inMat) {
    TVec<TCols, TType> result;
    for (size_t column = 0; column < TCols; ++column) {
        TType sum{};
        for (size_t row = 0; row < TRows; ++row) {
            sum = static_cast<TType>(sum + inVec[row] * inMat(row, column));
        }
        result[column] = sum;
    }
    return result;
}

template <size_t TRows, size_t TCols, Is::Arithmetic TType>
using TMatRowMajor = TMat<TRows, TCols, TType, Math::MatrixOrder::RowMajor>;

template <size_t TRows, size_t TCols, Is::Arithmetic TType>
using TMatColumnMajor = TMat<TRows, TCols, TType, Math::MatrixOrder::ColumnMajor>;

// Default (row-major) order. Use TMatColumnMajor for GLSL/OpenGL/Vulkan style storage.
using TMat2 = TMat<2, 2, float>;
using TMat3 = TMat<3, 3, float>;
using TMat4 = TMat<4, 4, float>;

using TMat2d = TMat<2, 2, double>;
using TMat3d = TMat<3, 3, double>;
using TMat4d = TMat<4, 4, double>;

// Rows x columns
using TMat2x3 = TMat<2, 3, float>;
using TMat2x4 = TMat<2, 4, float>;
using TMat3x2 = TMat<3, 2, float>;
using TMat3x4 = TMat<3, 4, float>;
using TMat4x2 = TMat<4, 2, float>;
using TMat4x3 = TMat<4, 3, float>;

namespace Math {

    template <size_t TRows, size_t TCols, Is::Arithmetic TType, MatrixOrder TOrder>
    [[nodiscard]] constexpr TMat<TCols, TRows, TType, TOrder> transpose(const TMat<TRows, TCols, TType, TOrder>& inMat) {
        TMat<TCols, TRows, TType, TOrder> result;
        for (size_t row = 0; row < TRows; ++row) {
            for (size_t column = 0; column < TCols; ++column) {
                result(column, row) = inMat(row, column);
            }
        }
        return result;
    }

    // inMat without inRow and inColumn, the matrix whose determinant is that element's minor
    template <size_t TRows, size_t TCols, Is::Arithmetic TType, MatrixOrder TOrder>
    requires (TRows > 1 && TCols > 1)
    [[nodiscard]] constexpr TMat<TRows - 1, TCols - 1, TType, TOrder> subMatrix(const TMat<TRows, TCols, TType, TOrder>& inMat, const size_t inRow, const size_t inColumn) {
        // Bounds check the removed element so a bad index throws rather than quietly removing nothing
        [[maybe_unused]] const TType& removed = inMat(inRow, inColumn);

        TMat<TRows - 1, TCols - 1, TType, TOrder> result;
        for (size_t row = 0; row < TRows - 1; ++row) {
            for (size_t column = 0; column < TCols - 1; ++column) {
                result(row, column) = inMat(row < inRow ? row : row + 1, column < inColumn ? column : column + 1);
            }
        }
        return result;
    }

    // Closed form up to 3x3, cofactor expansion beyond that. Meant for small matrices: the cost grows factorially.
    template <size_t TSize, Is::Arithmetic TType, MatrixOrder TOrder>
    requires std::is_signed_v<TType>
    [[nodiscard]] constexpr TType determinant(const TMat<TSize, TSize, TType, TOrder>& inMat) {
        const auto& m = inMat;
        if constexpr (TSize == 1) {
            return m(0, 0);
        } else if constexpr (TSize == 2) {
            return static_cast<TType>(m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0));
        } else if constexpr (TSize == 3) {
            return static_cast<TType>(
                m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1))
                - m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0))
                + m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0))
            );
        } else {
            TType result{};
            for (size_t column = 0; column < TSize; ++column) {
                const TType term = static_cast<TType>(m(0, column) * determinant(subMatrix(m, 0, column)));
                result = static_cast<TType>(column % 2 == 0 ? result + term : result - term);
            }
            return result;
        }
    }

    // Whether inMat is singular, or close enough that its inverse would be meaningless.
    // The determinant is taken with every row scaled to unit length, which bounds it to [-1, 1] and only lets it get
    // small when the rows are nearly dependent, so tiny or huge (but well-conditioned) matrices aren't flagged.
    // An exact 'det == 0' test isn't used because compilers may fuse a*b - c*d into an FMA on some targets
    // (e.g. GCC/Clang on arm64), which changes whether a rounded determinant lands exactly on zero.
    template <size_t TSize, Is::FloatingPoint TType, MatrixOrder TOrder>
    [[nodiscard]] constexpr bool isSingular(const TMat<TSize, TSize, TType, TOrder>& inMat, const TType inTolerance = tolerance<TType>) {
        TMat<TSize, TSize, TType, TOrder> unitRows;
        for (size_t row = 0; row < TSize; ++row) {
            TVec<TSize, TType> values = inMat.getRow(row);

            // Dividing by the largest element first keeps the squares inside normalize in [1, TSize], so rows with
            // huge or tiny elements neither overflow nor underflow. A zero row stays zero, making the determinant zero.
            TType largest = TType(0);
            for (size_t column = 0; column < TSize; ++column) {
                largest = max(largest, abs(values[column]));
            }
            if (largest > TType(0)) {
                values /= largest;
            }

            unitRows.setRow(row, normalize(values));
        }
        return abs(determinant(unitRows)) <= inTolerance;
    }

    // Throws Error::Math::SingularMatrix if inMat isSingular with inTolerance
    template <size_t TSize, Is::FloatingPoint TType, MatrixOrder TOrder>
    [[nodiscard]] constexpr TMat<TSize, TSize, TType, TOrder> inverse(const TMat<TSize, TSize, TType, TOrder>& inMat, const TType inTolerance = tolerance<TType>) {
        if (isSingular(inMat, inTolerance)) {
            throw Error::Math::SingularMatrix();
        }

        const TType det = determinant(inMat);

        if constexpr (TSize == 1) {
            return TMat<1, 1, TType, TOrder>(TType(1) / det);
        } else {
            // The adjugate (transposed cofactors) divided by the determinant
            TMat<TSize, TSize, TType, TOrder> result;
            for (size_t row = 0; row < TSize; ++row) {
                for (size_t column = 0; column < TSize; ++column) {
                    const TType cofactor = determinant(subMatrix(inMat, row, column));
                    result(column, row) = ((row + column) % 2 == 0 ? cofactor : -cofactor) / det;
                }
            }
            return result;
        }
    }

    template <size_t TRows, size_t TCols, Is::FloatingPoint TType, MatrixOrder TOrder>
    [[nodiscard]] constexpr bool isNearlyEqual(const TMat<TRows, TCols, TType, TOrder>& inA, const TMat<TRows, TCols, TType, TOrder>& inB, const TType inTolerance = tolerance<TType>) {
        for (size_t row = 0; row < TRows; ++row) {
            for (size_t column = 0; column < TCols; ++column) {
                if (!isNearlyEqual(inA(row, column), inB(row, column), inTolerance)) {
                    return false;
                }
            }
        }
        return true;
    }
}
