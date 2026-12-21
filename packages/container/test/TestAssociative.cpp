#include <iostream>
#include <random>

#include "TestShared.h"

#ifdef USING_CPPNS_MEMORY
#include "cppns/memory/Memory.h"
#endif

#include "cppns/container/Map.h"
#include "cppns/container/PriorityMap.h"
#include "cppns/container/MultiMap.h"
#include "cppns/container/PriorityMultiMap.h"
#include "cppns/container/Span.h"

#include "cppns/io/core/Printer.h"

enum class MapEnum : uint8_t {
    NONE,
    ONE,
    TWO,
    THREE,
    FOUR,
    FIVE,
    SIX,
    SEVEN,
    EIGHT,
    NINE
};

#ifdef USING_CPPNS_IO_CORE
static CBinaryWriter& operator<<(CBinaryWriter& inArchive, const MapEnum& obj) {
    inArchive << (size_t)obj;
    return inArchive;
}

static CStringWriter& operator<<(CStringWriter& inArchive, const MapEnum& obj) {
    inArchive << (size_t)obj;
    return inArchive;
}

static CTextWriter& operator<<(CTextWriter& inArchive, const MapEnum& obj) {
    inArchive << (size_t)obj;
    return inArchive;
}
#endif

std::string enumToString(const MapEnum val) {
    switch (val) {
        case MapEnum::NONE:
            return "NONE";
        case MapEnum::ONE:
            return "ONE";
        case MapEnum::TWO:
            return "TWO";
        case MapEnum::THREE:
            return "THREE";
        case MapEnum::FOUR:
            return "FOUR";
        case MapEnum::FIVE:
            return "FIVE";
        case MapEnum::SIX:
            return "SIX";
        case MapEnum::SEVEN:
            return "SEVEN";
        case MapEnum::EIGHT:
            return "EIGHT";
        case MapEnum::NINE:
            return "NINE";
    }
    return "";
}

template <typename TContainerType>
void containerTest(const std::string& containerName, TAssociativeContainer<TContainerType>& container) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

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
        auto pair = TPair<MapEnum, TType>{(MapEnum)vec[i], TUnfurled<TType>::template create<SObject>(vec[i], containerName)};
        ++i;
        return pair;
    });
    Assert::True(container.getSize() == 10);

    const size_t size = container.getSize();
    for (size_t v = 0; v < size; ++v) {
        auto enm = static_cast<MapEnum>(v);
        if (auto parent = sstl::getUnfurled(container.get(enm))) {
            print << "Key: " << enumToString(enm) << " ";
            Assert::True(v == parent->id);
            if (const auto object = dynamic_cast<SObject*>(parent)) {
                Assert::True(containerName == object->name);
            }
            parent->display();
            container.pop(enm);
        }
    }

    print << EOL;

    container.clear();

    Assert::True(container.isEmpty());
}

template <typename TContainerType>
void transferTest(const std::string& containerName, TAssociativeContainer<TContainerType>& container) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

    {
        print << "Map Transfer Test" << EOL;

        TMap<MapEnum, TType> from;
        from.push(MapEnum::NONE, TUnfurled<TType>::template create<SObject>((size_t)100, containerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const auto& obb : from) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << "to:" << EOL;
        for (const auto& obb : container) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }

        Assert::True(from.getSize() == 1);
        Assert::True(sstl::getUnfurled(from.get(MapEnum::NONE))->id == 100);

        from.transfer(container, MapEnum::NONE);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const auto& obb : from) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << "to:" << EOL;
        for (const auto& obb : container) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << EOL;

        Assert::True(from.isEmpty());
        Assert::True(container.getSize() == 1);
        Assert::True(sstl::getUnfurled(container.get(MapEnum::NONE))->id == 100);

        container.clear();

        Assert::True(container.isEmpty());
    }
}

template <typename TContainerType>
void appendTest(const std::string& containerName, TAssociativeContainer<TContainerType>& container) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

    if constexpr (std::is_copy_constructible_v<TType>) {
        {
            print << "Map Append Test" << EOL;

            container.push(MapEnum::TWO, TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            container.push(MapEnum::THREE, TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            container.push(MapEnum::ONE, TUnfurled<TType>::template create<SObject>((size_t)1, containerName));

            Assert::True(sstl::getUnfurled(container.get(MapEnum::TWO))->id == 5);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::THREE))->id == 8);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::ONE))->id == 1);

            TMap<MapEnum, TType> from;
            from.push(MapEnum::FIVE, TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            from.push(MapEnum::SIX, TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(MapEnum::FOUR, TUnfurled<TType>::template create<SObject>((size_t)10, containerName));

            Assert::True(sstl::getUnfurled(from.get(MapEnum::FIVE))->id == 50);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::SIX))->id == 80);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::FOUR))->id == 10);

            container.append(from);

            Assert::True(sstl::getUnfurled(container.get(MapEnum::FIVE))->id == 50);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::SIX))->id == 80);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::FOUR))->id == 10);

            for (const auto& obb : container) {
                print << "Key: " << enumToString(obb.first()) << " ";
                sstl::getUnfurled(obb.second())->display();
            }

            container.clear();

            Assert::True(container.isEmpty());
        }

        {
            print << "Priority Map Append Test" << EOL;

            container.push(MapEnum::TWO, TUnfurled<TType>::template create<SObject>((size_t)5, containerName));
            container.push(MapEnum::THREE, TUnfurled<TType>::template create<SObject>((size_t)8, containerName));
            container.push(MapEnum::ONE, TUnfurled<TType>::template create<SObject>((size_t)1, containerName));

            Assert::True(sstl::getUnfurled(container.get(MapEnum::TWO))->id == 5);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::THREE))->id == 8);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::ONE))->id == 1);

            TPriorityMap<MapEnum, TType> from;
            from.push(MapEnum::FIVE, TUnfurled<TType>::template create<SObject>((size_t)50, containerName));
            from.push(MapEnum::SIX, TUnfurled<TType>::template create<SObject>((size_t)80, containerName));
            from.push(MapEnum::FOUR, TUnfurled<TType>::template create<SObject>((size_t)10, containerName));

            Assert::True(sstl::getUnfurled(from.get(MapEnum::FIVE))->id == 50);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::SIX))->id == 80);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::FOUR))->id == 10);

            container.append(from);

            Assert::True(sstl::getUnfurled(container.get(MapEnum::FIVE))->id == 50);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::SIX))->id == 80);
            Assert::True(sstl::getUnfurled(container.get(MapEnum::FOUR))->id == 10);

            for (const auto& obb : container) {
                print << "Key: " << enumToString(obb.first()) << " ";
                sstl::getUnfurled(obb.second())->display();
            }

            container.clear();

            Assert::True(container.isEmpty());
        }
    }
}

#define SINGLE_TEST(...) \
    { print << EOL << "--------------------" << EOL << #__VA_ARGS__ " Test" << EOL; } \
    { __VA_ARGS__ container; containerTest(#__VA_ARGS__, container); transferTest(#__VA_ARGS__, container); appendTest(#__VA_ARGS__, container); }

#define DO_MAP_TEST(x) \
    print << EOL << EOL << "******************** " #x " ********************" << EOL << EOL; \
    SINGLE_TEST(x<MapEnum, Parent>) \
    SINGLE_TEST(x<MapEnum, TShared<Parent>>) \
    SINGLE_TEST(x<MapEnum, TUnique<Parent>>) \
    SINGLE_TEST(x<MapEnum, TUnique<Abstract>>) \
    { print << EOL << "--------------------" << EOL << #x " Constructor Test" << EOL; } \
    { x container{TPair{MapEnum::NONE, 0}, TPair{MapEnum::ONE, 5}, TPair{MapEnum::TWO, 10}}; for (const auto& pair : container) { print << pair.second() << EOL; } } \
    { print << EOL << "--------------------" << EOL << #x " Unique Constructor Test" << EOL; } \
    { x container{TPair{MapEnum::NONE, TUnique{0}}, TPair{MapEnum::ONE, TUnique{5}}, TPair{MapEnum::TWO, TUnique{10}}}; for (const auto& pair : container) { print << *pair.second().get() << EOL; } } \

void testSpan(const TSpan<MapEnum, int>& span) {
    for (const auto& val : span) {
        print << val.get().second() << EOL;
    }
}

cppns_main() {
    DO_MAP_TEST(TMap)
    DO_MAP_TEST(TMultiMap)
    DO_MAP_TEST(TPriorityMap)
    DO_MAP_TEST(TPriorityMultiMap)

    return 0;
}