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
void containerTest(const std::string& containerName, TSequenceContainer<TContainerType>& container) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    std::vector<size_t> vec;
    for (size_t i = 0; i < 10; ++i) {
        vec.push_back(i+500);
        Assert::True(vec[i] == i+500);
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    SHUFFLE(vec, rng);

    if constexpr (TContainerTraits<TContainerType>::bIsLimitedSize) {
        container.fill([&](const size_t index) {
            TType obj = TUnfurled<TType>::template create<SObject>(vec[index], containerName);
            return obj;
        });
    } else {
        container.resize(10, [&](const size_t index) {
            TType obj = TUnfurled<TType>::template create<SObject>(vec[index], containerName);
            return obj;
        });
    }

    Assert::True(container.getSize() == 10);

    const size_t size = container.getSize();
    for (size_t i = 0; i < size; ++i) {
        auto parent = sstl::getUnfurled(container.top());
        parent->display();
        if (const auto object = dynamic_cast<const SObject*>(parent)) {
            Assert::True(containerName == object->name);
        }
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            container.pop();
        }
    }
    print << EOL;

    if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
        container.clear();
        Assert::True(container.isEmpty());
    }
}


template <typename TContainerType>
void transferTest(const std::string& containerName, TSequenceContainer<TContainerType>& container) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    {
        print << "Vector Transfer Test" << EOL;

        TVector<TType> from;
        from.push(TUnfurled<TType>::template create<SObject>((size_t)100, containerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }

        Assert::True(from.getSize() == 1);
        Assert::True(from.contains(100));

        from.transfer(container, 0);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }
        print << EOL;

        Assert::True(from.isEmpty());
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(container.getSize() == 1);
        }
        Assert::True(container.contains(100));

        container.clear();

        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(container.isEmpty());
        }
    }

    {
        print << "List Transfer Test" << EOL;

        TList<TType> from;
        from.push(TUnfurled<TType>::template create<SObject>((size_t)100, containerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }

        Assert::True(from.getSize() == 1);
        Assert::True(from.contains(100));

        from.transfer(container, 0);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) { sstl::getUnfurled(obb)->display(); }
        print << "to:" << EOL;
        for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }
        print << EOL;

        Assert::True(from.isEmpty());
        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(container.getSize() == 1);
        }
        Assert::True(container.contains(100));

        container.clear();

        if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
            Assert::True(container.isEmpty());
        }
    }
}

template <typename TContainerType>
void appendTest(const std::string& containerName, TSequenceContainer<TContainerType>& container) {

    using TType = typename TSequenceContainer<TContainerType>::TType;

    if constexpr (std::is_copy_constructible_v<TType> && !TSequenceContainer<TContainerType>::bIsLimitedSize) {
        {
            print << "Vector Append Test" << EOL;

            container.push(TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)1, containerName));

            Assert::True(container.containsAll(1, 5, 8));

            TVector<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)10, containerName));

            Assert::True(from.containsAll(10, 50, 80));

            container.append(from);

            for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }

            Assert::True(container.containsAll(1, 5, 8, 10, 50, 80));

            container.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(container.isEmpty());
            }
        }

        {
            print << "List Append Test" << EOL;

            container.push(TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)1, containerName));

            Assert::True(container.containsAll(1, 5, 8));

            TList<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)10, containerName));

            Assert::True(from.containsAll(10, 50, 80));

            container.append(from);

            for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }

            Assert::True(container.containsAll(1, 5, 8, 10, 50, 80));

            container.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(container.isEmpty());
            }
        }

        {
            print << "Forward List Append Test" << EOL;

            container.push(TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            container.push(TUnfurled<TType>::template create<SObject>((size_t)1, containerName));

            Assert::True(container.containsAll(1, 5, 8));

            TForwardList<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>((size_t)10, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)50, containerName));

            Assert::True(from.containsAll(10, 50, 80));

            container.append(from);

            for (const TType& obb : container) { sstl::getUnfurled(obb)->display(); }

            Assert::True(container.containsAll(1, 5, 8, 10, 50, 80));

            container.clear();

            if constexpr (!TContainerTraits<TContainerType>::bIsLimitedSize) {
                Assert::True(container.isEmpty());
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

void testSpan(const TSpan<int>& span) {
    for (const auto& val : span) {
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