#include <iostream>
#include <random>

#include "TestShared.h"
#include "cppns/memory/Memory.h"

#include "cppns/container/Array.h"
#include "cppns/container/Deque.h"
#include "cppns/container/ForwardList.h"
#include "cppns/container/Vector.h"
#include "cppns/container/MaxHeap.h"
#include "cppns/container/MinHeap.h"
#include "cppns/container/List.h"
#include "cppns/container/Queue.h"
#include "cppns/container/Span.h"
#include "cppns/container/Stack.h"

#include "cppns/io/core/Printer.h"

template <typename TContainerType>
void containerTest(const std::string& inContainerName, TSequenceContainer<TContainerType>& inContainer) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    std::vector<int> vec;
    for (int i = 0; i < 10; ++i) {
        vec.push_back(i+500);
        Assert::True(vec[i] == i+500);
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    SHUFFLE(vec, rng);

    if constexpr (TContainerTraits<TContainerType>::bIsLimitedSize) {
        inContainer.fill([&](const size_t inIndex) {
            TType obj = TUnfurled<TType>::template create<SObject>(vec[inIndex], inContainerName);
            return obj;
        });
    } else {
        inContainer.resize(10, [&](const size_t inIndex) {
            TType obj = TUnfurled<TType>::template create<SObject>(vec[inIndex], inContainerName);
            return obj;
        });
    }

    Assert::True(inContainer.getSize() == 10);

    const size_t size = inContainer.getSize();
    for (size_t i = 0; i < size; ++i) {
        auto parent = sstl::getUnfurled(inContainer.top());
        parent->display();
        if (const auto object = dynamic_cast<const SObject*>(parent)) {
            Assert::True(inContainerName == object->mName);
        }
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            inContainer.pop();
        }
    }
    print << EOL;

    if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
        inContainer.clear();
        Assert::True(inContainer.isEmpty());
    }
}


template <typename TContainerType>
void transferTest(const std::string& inContainerName, TSequenceContainer<TContainerType>& inContainer) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    {
        print << "Vector Transfer Test" << EOL;

        TVector<TType> from;
        from.push(TUnfurled<TType>::template create<SObject>(100, inContainerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }

        Assert::True(from.getSize() == 1);
        Assert::True(from.contains(100));

        from.transfer(inContainer, 0);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }
        print << EOL;

        Assert::True(from.isEmpty());
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(inContainer.getSize() == 1);
        }
        Assert::True(inContainer.contains(100));

        inContainer.clear();

        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(inContainer.isEmpty());
        }
    }

    {
        print << "List Transfer Test" << EOL;

        TList<TType> from;
        from.push(TUnfurled<TType>::template create<SObject>(100, inContainerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }

        Assert::True(from.getSize() == 1);
        Assert::True(from.contains(100));

        from.transfer(inContainer, 0);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }
        print << EOL;

        Assert::True(from.isEmpty());
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(inContainer.getSize() == 1);
        }
        Assert::True(inContainer.contains(100));

        inContainer.clear();

        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(inContainer.isEmpty());
        }
    }
}

template <typename TContainerType>
void appendTest(const std::string& inContainerName, TSequenceContainer<TContainerType>& inContainer) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    if constexpr (std::is_copy_constructible_v<TType> && !TSequenceContainer<TContainerType>::bIsLimitedSize) {
        {
            print << "Vector Append Test" << EOL;

            inContainer.push(TUnfurled<TType>::template create<SObject>(5, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(8, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(1, inContainerName));

            Assert::True(inContainer.containsAll(1, 5, 8));

            TVector<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>(50, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(80, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(10, inContainerName));

            Assert::True(from.containsAll(10, 50, 80));

            inContainer.append(from);

            for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }

            Assert::True(inContainer.containsAll(1, 5, 8, 10, 50, 80));

            inContainer.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(inContainer.isEmpty());
            }
        }

        {
            print << "List Append Test" << EOL;

            inContainer.push(TUnfurled<TType>::template create<SObject>(5, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(8, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(1, inContainerName));

            Assert::True(inContainer.containsAll(1, 5, 8));

            TList<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>(50, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(80, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(10, inContainerName));

            Assert::True(from.containsAll(10, 50, 80));

            inContainer.append(from);

            for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }

            Assert::True(inContainer.containsAll(1, 5, 8, 10, 50, 80));

            inContainer.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(inContainer.isEmpty());
            }
        }

        {
            print << "Forward List Append Test" << EOL;

            inContainer.push(TUnfurled<TType>::template create<SObject>(5, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(8, inContainerName));
            inContainer.push(TUnfurled<TType>::template create<SObject>(1, inContainerName));

            Assert::True(inContainer.containsAll(1, 5, 8));

            TForwardList<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>(10, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(80, inContainerName));
            from.push(TUnfurled<TType>::template create<SObject>(50, inContainerName));

            Assert::True(from.containsAll(10, 50, 80));

            inContainer.append(from);

            for (const TType& obb : inContainer) { sstl::getUnfurled(obb)->display(); }

            Assert::True(inContainer.containsAll(1, 5, 8, 10, 50, 80));

            inContainer.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(inContainer.isEmpty());
            }
        }
    }
}

#define SINGLE_TEST(...) \
    { print << EOL << "--------------------" << EOL << #__VA_ARGS__ " Test" << EOL; } \
    { __VA_ARGS__ container; containerTest(#__VA_ARGS__, container); transferTest(#__VA_ARGS__, container); appendTest(#__VA_ARGS__, container); }

#define SINGLE_TEST_ARRAY(...) \
    { print << EOL << "--------------------" << EOL << #__VA_ARGS__ " Test" << EOL; } \
    { __VA_ARGS__ container; containerTest(#__VA_ARGS__, container); }

#define DO_TEST(x) \
    print << EOL << EOL << "******************** " #x " ********************" << EOL << EOL; \
    SINGLE_TEST(x<Parent>) \
    SINGLE_TEST(x<TShared<Parent>>) \
    SINGLE_TEST(x<TUnique<Parent>>) \
    SINGLE_TEST(x<TUnique<Abstract>>) \
    { print << EOL << "--------------------" << EOL << #x " Constructor Test" << EOL; } \
    { x container{0, 5, 10}; for (auto& i : container) { print << i << EOL; } } \
    { print << EOL << "--------------------" << EOL << #x " Unique Constructor Test" << EOL; } \
    { x container{TUnique{0}, TUnique{5}, TUnique{10}}; for (auto& i : container) { print << *i << EOL; } }


#define DO_ARRAY_TEST(x) \
    print << EOL << EOL << "******************** " #x " ********************" << EOL << EOL; \
    SINGLE_TEST_ARRAY(x<Parent, 10>) \
    SINGLE_TEST_ARRAY(x<TShared<Parent>, 10>) \
    SINGLE_TEST_ARRAY(x<TUnique<Parent>, 10>) \
    SINGLE_TEST_ARRAY(x<TUnique<Abstract>, 10>) \
    { print << EOL << "--------------------" << EOL << #x " Constructor Test" << EOL; } \
    { x<int, 3> container{0, 5, 10}; for (auto& i : container) { print << i << EOL; } } \
    { print << EOL << "--------------------" << EOL << #x " Unique Constructor Test" << EOL; } \
    { x<TUnique<int>, 3> container{TUnique{0}, TUnique{5}, TUnique{10}}; for (auto& i : container) { print << *i << EOL; } }

void testSpan(const TSpan<int>& inSpan) {
    for (const auto& val : inSpan) {
        print << val.get() << EOL;
    }
}

cppns_main() {

    DO_TEST(TVector)
    DO_TEST(TMaxHeap)
    DO_TEST(TMinHeap)
    DO_TEST(TDeque)
    DO_TEST(TList)
    DO_TEST(TForwardList)
    DO_ARRAY_TEST(TArray)
    DO_TEST(TStack)
    DO_TEST(TQueue)

    return 0;
}