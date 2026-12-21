#include <iostream>
#include <random>

#include "TestShared.h"
#include "cppns/memory/Memory.h"

#include "cppns/container/MultiSet.h"
#include "cppns/container/PriorityMultiSet.h"
#include "cppns/container/Set.h"
#include "cppns/container/PrioritySet.h"
#include "cppns/container/Span.h"

#include "cppns/io/core/Printer.h"

template <typename TContainerType>
void containerTest(const std::string& containerName, TSelfAssociativeContainer<TContainerType>& container) {

    using TType = typename TSelfAssociativeContainer<TContainerType>::TType;

    std::vector<size_t> vec;
    for (size_t i = 0; i < 10; ++i) {
        vec.push_back(i);
        Assert::True(vec[i] == i);
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    SHUFFLE(vec, rng);

    size_t i = 0;

    container.resize(10, [&] {
        auto object = TUnfurled<TType>::template create<SObject>(vec[i], containerName);
        ++i;
        return object;
    });
    Assert::True(container.getSize() == 10);

    const size_t size = container.getSize();
    for (size_t v = 0; v < size; ++v) {
        auto parent = sstl::getUnfurled(container.top());
        parent->display();
        if (const auto object = dynamic_cast<const SObject*>(parent)) {
            Assert::True(containerName == object->name);
        }
        container.pop();
    }
    print << EOL;

    container.clear();

    Assert::True(container.isEmpty());
}

template <typename TContainerType>
void transferTest(const std::string& containerName, TSelfAssociativeContainer<TContainerType>& container) {

    using TType = typename TSelfAssociativeContainer<TContainerType>::TType;

    {
        print << "Set Transfer Test" << EOL;

        TSet<TType> from;
        from.push(TUnfurled<TType>::template create<SObject>((size_t)100, containerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) {sstl::getUnfurled(obb)->display();}
        print << "to:" << EOL;
        for (const TType& obb : container) {sstl::getUnfurled(obb)->display();}

        Assert::True(from.getSize() == 1);
        Assert::True(sstl::getUnfurled(from.top())->id == 100);

        from.transfer(container, const_cast<TType&>(from.top()));

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const TType& obb : from) {sstl::getUnfurled(obb)->display();}
        print << "to:" << EOL;
        for (const TType& obb : container) {sstl::getUnfurled(obb)->display();}
        print << EOL;

        Assert::True(from.isEmpty());
        Assert::True(container.getSize() == 1);
        Assert::True(sstl::getUnfurled(container.top())->id == 100);

        container.clear();

        Assert::True(container.isEmpty());
    }
}

template <typename TContainerType>
void appendTest(const std::string& containerName, TSelfAssociativeContainer<TContainerType>& container) {

    using TType = typename TSelfAssociativeContainer<TContainerType>::TType;

    if constexpr (std::is_copy_constructible_v<TType>) {
        {
            print << "Set Append Test" << EOL;

            container.push(TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 5);
            container.push(TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 5);
            container.push(TUnfurled<TType>::template create<SObject>((size_t)1, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 1);

            TSet<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(TUnfurled<TType>::template create<SObject>((size_t)10, containerName));

            {
                std::vector numbers = {10, 50, 80};

                for (auto& obb : from) {
                    int idd = sstl::getUnfurled(obb)->id;
                    Assert::True(CONTAINS(numbers, idd));
                    ERASE(numbers, idd);
                }

                Assert::True(numbers.empty());
            }

            container.append(from);

            for (const TType& obb : container) {sstl::getUnfurled(obb)->display();}

            // Hashed types do not guarantee order
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) {
                TContainerType copyOf;
                copyOf.append(container);

                Assert::True(sstl::getUnfurled(copyOf.top())->id == 1);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 5);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 8);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 10);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 50);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 80);
            } else {
                std::vector numbers = {1, 5, 8, 10, 50, 80};

                for (auto& obb : container) {
                    int idd = sstl::getUnfurled(obb)->id;
                    Assert::True(CONTAINS(numbers, idd));
                    ERASE(numbers, idd);
                }

                Assert::True(numbers.empty());
            }

            container.clear();

            Assert::True(container.isEmpty());
        }

        {
            print << "Priority Set Append Test" << EOL;

            container.push(TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 5);
            container.push(TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 5);
            container.push(TUnfurled<TType>::template create<SObject>((size_t)1, containerName));
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) Assert::True(sstl::getUnfurled(container.top())->id == 1);

            TPrioritySet<TType> from;
            from.push(TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            Assert::True(sstl::getUnfurled(from.top())->id == 50);
            from.push(TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            Assert::True(sstl::getUnfurled(from.top())->id == 50);
            from.push(TUnfurled<TType>::template create<SObject>((size_t)10, containerName));
            Assert::True(sstl::getUnfurled(from.top())->id == 10);

            container.append(from);

            for (const TType& obb : container) {sstl::getUnfurled(obb)->display();}

            // Hashed types do not guarantee order
            if constexpr (!TContainerTraits<TContainerType>::bHasHashing) {
                TContainerType copyOf;
                copyOf.append(container);

                Assert::True(sstl::getUnfurled(copyOf.top())->id == 1);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 5);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 8);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 10);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 50);
                copyOf.pop();
                for (const TType& obb : copyOf) {sstl::getUnfurled(obb)->display();}
                Assert::True(sstl::getUnfurled(copyOf.top())->id == 80);
            } else {
                std::vector numbers = {1, 5, 8, 10, 50, 80};

                for (auto& obb : container) {
                    int idd = sstl::getUnfurled(obb)->id;
                    Assert::True(CONTAINS(numbers, idd));
                    ERASE(numbers, idd);
                }

                Assert::True(numbers.empty());
            }

            container.clear();

            Assert::True(container.isEmpty());
        }
    }
}

#define SINGLE_TEST(...) \
    { print << EOL << "--------------------" << EOL << #__VA_ARGS__ " Test" << EOL; } \
    { __VA_ARGS__ container; containerTest(#__VA_ARGS__, container); transferTest(#__VA_ARGS__, container); appendTest(#__VA_ARGS__, container); }

#define DO_ASSOCIATIVE_TEST(x) \
    print << EOL << EOL << "******************** " #x " ********************" << EOL << EOL; \
    SINGLE_TEST(x<Parent>) \
    SINGLE_TEST(x<TShared<Parent>>) \
    SINGLE_TEST(x<TUnique<Parent>>) \
    SINGLE_TEST(x<TUnique<Abstract>>) \
    { print << EOL << "--------------------" << EOL << #x " Constructor Test" << EOL; } \
    { x container{0, 5, 10}; for (const int& i : container) { print << i << EOL; } } \
    { print << EOL << "--------------------" << EOL << #x " Unique Constructor Test" << EOL; } \
    { x container{TUnique{0}, TUnique{5}, TUnique{10}}; for (const TUnique<int>& i : container) { print << *i.get() << EOL; } }

void testSpan(const TSpan<int>& span) {
    for (const auto& val : span) {
        print << val.get() << EOL;
    }
}

cppns_main() {

    DO_ASSOCIATIVE_TEST(TSet)
    DO_ASSOCIATIVE_TEST(TMultiSet)
    DO_ASSOCIATIVE_TEST(TPrioritySet)
    DO_ASSOCIATIVE_TEST(TPriorityMultiSet)

    return 0;
}