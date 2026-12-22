#include "cppns/math/core/Mat.h"

#include <type_traits>
#include <utility>

// Layout and type properties that matter for handing matrices to other APIs
static_assert(sizeof(TMat4) == 16 * sizeof(float));
static_assert(sizeof(TMat<3, 2, double, Matrix::Order::COLUMN_MAJOR>) == 6 * sizeof(double));
static_assert(std::is_trivially_copyable_v<TMat4> && std::is_standard_layout_v<TMat4>);
static_assert(std::is_trivially_copyable_v<TMat<4, 4, float, Matrix::Order::COLUMN_MAJOR>> && std::is_standard_layout_v<TMat<4, 4, float, Matrix::Order::COLUMN_MAJOR>>);
static_assert(TMat2x3::rows() == 2 && TMat2x3::columns() == 3);
static_assert(TMat4::order() == Matrix::Order::ROW_MAJOR);

// Implicit conversion from a scalar would make 'mat == 0' and similar silently compile
static_assert(!std::is_convertible_v<float, TMat3>);

// Conversions that can't lose anything are implicit, the rest need an explicit conversion
static_assert(std::is_convertible_v<TMat<2, 3, int32>, TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR>>);
static_assert(std::is_convertible_v<TMat<2, 3, float>, TMat<2, 3, double>>);
static_assert(std::is_convertible_v<TMat<2, 3, int32>, TMat<2, 3, double, Matrix::Order::COLUMN_MAJOR>>);
static_assert(!std::is_convertible_v<TMat<2, 3, double>, TMat<2, 3, float>>);
static_assert(!std::is_convertible_v<TMat<2, 3, float>, TMat<2, 3, int32>>);
static_assert(!std::is_convertible_v<TMat<2, 3, int32>, TMat<2, 3, uint32>>);
static_assert(!std::is_convertible_v<TMat<2, 3, double>, TMat<2, 3, float, Matrix::Order::COLUMN_MAJOR>>);
static_assert(std::is_constructible_v<TMat<2, 3, float>, TMat<2, 3, double>>);

// The element list is always written row by row; only data() shows the storage order
static_assert([] {
    constexpr TMat<2, 3, int32> rowMajor {
        1, 2, 3,
        4, 5, 6
    };
    constexpr TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR> columnMajor {
        1, 2, 3,
        4, 5, 6
    };

    constexpr int32 rowExpected[] = {1, 2, 3, 4, 5, 6};
    constexpr int32 columnExpected[] = {1, 4, 2, 5, 3, 6};

    for (size_t i = 0; i < 6; ++i) {
        if (rowMajor.data()[i] != rowExpected[i] || columnMajor.data()[i] != columnExpected[i]) {
            return false;
        }
    }
    return rowMajor(0, 2) == 3 && columnMajor(0, 2) == 3 && rowMajor(1, 0) == 4 && columnMajor(1, 0) == 4;
}());

// Converting order keeps the logical matrix, and converting back is lossless
static_assert([] {
    constexpr TMat<2, 3, int32> rowMajor{
        1, 2, 3,
        4, 5, 6
    };
    constexpr TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR> columnMajor(rowMajor);

    return columnMajor == TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR>{1, 2, 3, 4, 5, 6}
        && TMat<2, 3, int32>(columnMajor) == rowMajor;
}());

// Products with mixed orders give the same matrix as with matching orders
static_assert([] {
    constexpr TMat<2, 3, int32> a{
        1, 2, 3,
        4, 5, 6
    };
    constexpr TMat<3, 2, int32, Matrix::Order::COLUMN_MAJOR> b{
        7, 8, 9,
        10, 11, 12
    };

    constexpr auto product = a * b;

    static_assert(std::is_same_v<std::remove_const_t<decltype(product)>, TMat<2, 2, int32>>);
    return product == TMat<2, 2, int32>{58, 64, 139, 154}
        && product == a * TMat<3, 2, int32>(b);
}());

// Everything that doesn't depend on the order must behave identically in both
template <Matrix::Order TOrder>
constexpr static bool behavesTheSameInOrder() {
    using TMat2x3i = TMat<2, 3, int32, TOrder>;
    using TMat3x2i = TMat<3, 2, int32, TOrder>;
    using TMat2i = TMat<2, 2, int32, TOrder>;
    using TMat3i = TMat<3, 3, int32, TOrder>;
    using TMat4i = TMat<4, 4, int32, TOrder>;

    bool ok = true;

    // Construction
    ok = ok && TMat2i() == TMat2i{0, 0, 0, 0};
    ok = ok && TMat2i(3) == TMat2i{3, 0, 0, 3};
    ok = ok && TMat2x3i(1) == TMat2x3i{1, 0, 0, 0, 1, 0};
    ok = ok && TMat3i::identity() == TMat3i(1);
    ok = ok && TMat2x3i::fromRows(TVec3i{1, 2, 3}, TVec3i{4, 5, 6}) == TMat2x3i{1, 2, 3, 4, 5, 6};
    ok = ok && TMat2x3i::fromColumns(TVec2i{1, 4}, TVec2i{2, 5}, TVec2i{3, 6}) == TMat2x3i{1, 2, 3, 4, 5, 6};

    // Access
    TMat2x3i a{
        1, 2, 3,
        4, 5, 6
    };

    ok = ok && a(1, 2) == 6 && a.getRow(1) == TVec3i{4, 5, 6} && a.getColumn(2) == TVec2i{3, 6};
    a.setRow(0, TVec3i{7, 8, 9});
    a.setColumn(1, TVec2i{-1, -2});
    a(1, 2) = 10;
    ok = ok && a == TMat2x3i{7, -1, 9, 4, -2, 10};

    // Element-wise arithmetic
    const TMat2i m{1, 2, 3, 4};
    ok = ok && m + m == 2 * m && m * 2 == TMat2i{2, 4, 6, 8} && (m * 2) / 2 == m;
    ok = ok && m - m == TMat2i() && -m == TMat2i{-1, -2, -3, -4};

    // Products
    const TMat2x3i b{1, 2, 3, 4, 5, 6};
    const TMat3x2i c{7, 8, 9, 10, 11, 12};
    ok = ok && b * c == TMat2i{58, 64, 139, 154};
    ok = ok && b * TVec3i{1, 0, -1} == TVec2i{-2, -2};
    ok = ok && TVec2i{1, 2} * b == TVec3i{9, 12, 15};
    ok = ok && TMat3i::identity() * TVec3i{4, 5, 6} == TVec3i{4, 5, 6};
    TMat2i squared = m;
    squared *= m;
    ok = ok && squared == TMat2i{7, 10, 15, 22};

    // Transpose
    ok = ok && Math::transpose(b) == TMat3x2i{1, 4, 2, 5, 3, 6} && Math::transpose(Math::transpose(b)) == b;

    // Determinants
    ok = ok && Math::determinant(TMat2i{4, 7, 2, 6}) == 10;
    ok = ok && Math::determinant(TMat3i{6, 1, 1, 4, -2, 5, 2, 8, 7}) == -306;
    ok = ok && Math::determinant(TMat4i{
        1, 0, 2, -1,
        3, 0, 0, 5,
        2, 1, 4, -3,
        1, 0, 5, 0
    }) == 30;
    ok = ok && Math::subMatrix(TMat3i{1, 2, 3, 4, 5, 6, 7, 8, 9}, 1, 0) == TMat2i{2, 3, 8, 9};

    // Inverses
    using TMat2f = TMat<2, 2, float, TOrder>;
    using TMat4dOrdered = TMat<4, 4, double, TOrder>;
    ok = ok && Math::isNearlyEqual(Math::inverse(TMat2f{4, 7, 2, 6}), TMat2f{0.6f, -0.7f, -0.2f, 0.4f});
    const TMat4dOrdered d{
        1, 0, 2, -1,
        3, 0, 0, 5,
        2, 1, 4, -3,
        1, 0, 5, 0
    };
    ok = ok && Math::isNearlyEqual(d * Math::inverse(d), TMat4dOrdered::identity());
    ok = ok && Math::isNearlyEqual(Math::inverse(Math::inverse(d)), d);

    // Singularity is about the rows being dependent, not the size of the elements
    ok = ok && Math::isSingular(TMat2f{1, 2, 2, 4}) && Math::isSingular(TMat2f{0.1f, 0.2f, 0.2f, 0.4f});
    ok = ok && Math::isSingular(TMat2f{1, 2, 0, 0});
    ok = ok && !Math::isSingular(TMat2f(1e-20f)) && !Math::isSingular(TMat4dOrdered(1e200)) && !Math::isSingular(d);
    ok = ok && Math::isNearlyEqual(Math::inverse(TMat2f(1e-20f)), TMat2f(1e20f));

    return ok;
}

static_assert(behavesTheSameInOrder<Matrix::Order::ROW_MAJOR>());
static_assert(behavesTheSameInOrder<Matrix::Order::COLUMN_MAJOR>());

// Input should always be row major order, column major is implicitly converted
constexpr static bool expectRowMajor(TMat<2, 3, int32> inRowMajor) {
    constexpr int32 expected[] = {1, 2, 3, 4, 5, 6};

    for (size_t i = 0; i < 6; ++i) {
        if (inRowMajor.data()[i] != expected[i]) {
            return false;
        }
    }

    return true;
}

static_assert(expectRowMajor(TMat<2, 3, int32>{
    1, 2, 3,
    4, 5, 6
}));

static_assert(expectRowMajor(TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR>{
    1, 2, 3,
    4, 5, 6
}));

// Input should always be column major order, row major is implicitly converted
constexpr static bool expectColumnMajor(TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR> inColumnMajor) {
    constexpr int32 expected[] = {1, 4, 2, 5, 3, 6};

    for (size_t i = 0; i < 6; ++i) {
        if (inColumnMajor.data()[i] != expected[i]) {
            return false;
        }
    }

    return true;
}

static_assert(expectColumnMajor(TMat<2, 3, int32>{
    1, 2, 3,
    4, 5, 6
}));

static_assert(expectColumnMajor(TMat<2, 3, int32, Matrix::Order::COLUMN_MAJOR>{
    1, 2, 3,
    4, 5, 6
}));

cppns_main() {

    // The same checks at runtime, where sqrt (used by isSingular through normalize) takes its runtime path and the
    // compiler is free to fuse multiply-adds
    {
        Assert::True(behavesTheSameInOrder<Matrix::Order::ROW_MAJOR>(), "Row-major matrices should pass every runtime check");
        Assert::True(behavesTheSameInOrder<Matrix::Order::COLUMN_MAJOR>(), "Column-major matrices should pass every runtime check");
    }

    // Inverting a singular matrix throws instead of producing infinities
    {
        bool threw = false;
        try {
            [[maybe_unused]] const TMat2 inverse = Math::inverse(TMat2{1, 2, 2, 4});
        } catch (const Error::Math::SingularMatrix&) {
            threw = true;
        }
        Assert::True(threw, "Inverting a singular matrix should throw SingularMatrix");
    }

    // This one's determinant is exactly 0 without FMA but about -1.6e-9 with it (e.g. arm64), so an exact zero test
    // would throw on some platforms and return a garbage inverse on others
    {
        volatile float scale = 1.0f;
        const TMat2 nearlySingular = TMat2{0.1f, 0.2f, 0.2f, 0.4f} * static_cast<float>(scale);
        bool threw = false;
        try {
            [[maybe_unused]] const TMat2 inverse = Math::inverse(nearlySingular);
        } catch (const Error::Math::SingularMatrix&) {
            threw = true;
        }
        Assert::True(threw, "Inverting a matrix with dependent rows should throw SingularMatrix on every platform");
    }

    // Out of range access throws, for either index
    {
        const TMat2x3 mat;
        int throwCount = 0;
        for (const auto& [row, column] : {std::pair<size_t, size_t>{2, 0}, std::pair<size_t, size_t>{0, 3}}) {
            try {
                [[maybe_unused]] const float value = mat(row, column);
            } catch (const Error::Math::IndexOutOfRange&) {
                ++throwCount;
            }
        }
        Assert::True(throwCount == 2, "Indexing past the last row or column should throw IndexOutOfRange");
    }

#if USING_CXX23 && defined(__cpp_multidimensional_subscript)
    // m[row, column] is the same element as m(row, column)
    {
        TMat2 mat{1, 2, 3, 4};
        mat[1, 0] = 5;
        Assert::True(mat(1, 0) == 5 && mat[0, 1] == 2, "Multidimensional subscript should match operator()");
    }
#endif

    return 0;
}
