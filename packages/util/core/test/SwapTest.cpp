#include "cppns/io/core/Printer.h"

#include "cppns/util/core/Swap.h"

#include "TestShared.h"

// Can't be moved, so it can only be swapped through its own swap
struct SPinned {
    explicit SPinned(const int inValue): mValue(inValue) {}
    SPinned(SPinned&&) = delete;

    friend void swap(SPinned& lhs, SPinned& rhs) noexcept { std::swap(lhs.mValue, rhs.mValue); }

    int mValue;
};

struct SCelsius {
    int mDegrees;
};
struct SKelvin {
    int mDegrees;
};

void swap(SCelsius& inCelsius, SKelvin& inKelvin) { std::swap(inCelsius.mDegrees, inKelvin.mDegrees); }

void swap(SKelvin& inKelvin, SCelsius& inCelsius) { swap(inCelsius, inKelvin); }

constexpr static bool swapsValuesAtCompileTime() {
    int first = 1, second = 2;
    Swap::value(first, second);
    return first == 2 && second == 1;
}

constexpr static bool swapsPairsAtCompileTime() {
    TPair first{1, 'a'};
    TPair second{2, 'b'};
    Swap::value(first, second);
    return first.first() == 2 && first.second() == 'b' && second.first() == 1 && second.second() == 'a';
}

static_assert(swapsValuesAtCompileTime());
static_assert(swapsPairsAtCompileTime());

static_assert(noexcept(Swap::value(std::declval<int&>(), std::declval<int&>())));
static_assert(noexcept(Swap::value(std::declval<SPinned&>(), std::declval<SPinned&>())));
static_assert(!noexcept(Swap::value(std::declval<SCelsius&>(), std::declval<SKelvin&>())));

static void testObjects() {
    SObject first{0, "Hello"};
    SObject second{1, "World"};

    Swap::value(first, second);

    print << "Swapped objects: " << first.mName << " " << second.mName << EOL;
    Assert::Equal(first.mId, 1);
    Assert::Equal(first.mName, "World");
    Assert::Equal(second.mId, 0);
    Assert::Equal(second.mName, "Hello");
}

static void testPairs() {
    TPair first{1, std::string("Hello")};
    TPair second{2, std::string("World")};

    Swap::value(first, second);

    print << "Swapped pairs: " << first.second() << " " << second.second() << EOL;
    Assert::Equal(first.first(), 2);
    Assert::Equal(first.second(), "World");
    Assert::Equal(second.first(), 1);
    Assert::Equal(second.second(), "Hello");
}

static void testOwnSwap() {
    SPinned first{1};
    SPinned second{2};

    Swap::value(first, second);

    Assert::Equal(first.mValue, 2);
    Assert::Equal(second.mValue, 1);
}

static void testPairMemberOwnSwap() {
    TPair<SPinned, int> first{1, 10};
    TPair<SPinned, int> second{2, 20};

    Swap::value(first, second);

    Assert::Equal(first.first().mValue, 2);
    Assert::Equal(first.second(), 20);
    Assert::Equal(second.first().mValue, 1);
    Assert::Equal(second.second(), 10);
}

static void testDifferentTypes() {
    SCelsius celsius{1};
    SKelvin kelvin{2};

    Swap::value(celsius, kelvin);

    Assert::Equal(celsius.mDegrees, 2);
    Assert::Equal(kelvin.mDegrees, 1);
}

cppns_main() {
    testObjects();
    testPairs();
    testOwnSwap();
    testPairMemberOwnSwap();
    testDifferentTypes();
    return 0;
}
