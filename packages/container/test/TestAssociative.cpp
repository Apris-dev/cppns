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
static CBinaryWriter& operator<<(CBinaryWriter& inArchive, const MapEnum& inObj) {
    inArchive << (size_t)inObj;
    return inArchive;
}

static CStringWriter& operator<<(CStringWriter& inArchive, const MapEnum& inObj) {
    inArchive << (size_t)inObj;
    return inArchive;
}

static CTextWriter& operator<<(CTextWriter& inArchive, const MapEnum& inObj) {
    inArchive << (size_t)inObj;
    return inArchive;
}
#endif

std::string enumToString(const MapEnum inVal) {
    switch (inVal) {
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
void containerTest(const std::string& inContainerName, TAssociativeContainer<TContainerType>& inContainer) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

    std::vector<int> vec;
    for (int i = 0; i < 10; ++i) {
        vec.push_back(i);
        Assert::True(vec[i] == i);
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    SHUFFLE(vec, rng);

    size_t i = 0;

    inContainer.resize(10, [&] {
        auto pair = TPair<MapEnum, TType>{(MapEnum)vec[i], TUnfurled<TType>::template create<SObject>(vec[i], inContainerName)};
        ++i;
        return pair;
    });
    Assert::True(inContainer.getSize() == 10);

    const size_t size = inContainer.getSize();
    for (size_t v = 0; v < size; ++v) {
        auto enm = static_cast<MapEnum>(v);
        if (auto parent = sstl::getUnfurled(inContainer.get(enm))) {
            print << "Key: " << enumToString(enm) << " ";
            Assert::True(v == parent->mId);
            if (const auto object = dynamic_cast<SObject*>(parent)) {
                Assert::True(inContainerName == object->mName);
            }
            parent->display();
            inContainer.pop(enm);
        }
    }

    print << EOL;

    inContainer.clear();

    Assert::True(inContainer.isEmpty());
}

template <typename TContainerType>
void transferTest(const std::string& inContainerName, TAssociativeContainer<TContainerType>& inContainer) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

    {
        print << "Map Transfer Test" << EOL;

        TMap<MapEnum, TType> from;
        from.push(MapEnum::NONE, TUnfurled<TType>::template create<SObject>(100, inContainerName));

        print << "Pre Transfer" << EOL;
        print << "from:" << EOL;
        for (const auto& obb : from) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << "to:" << EOL;
        for (const auto& obb : inContainer) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }

        Assert::True(from.getSize() == 1);
        Assert::True(sstl::getUnfurled(from.get(MapEnum::NONE))->mId == 100);

        from.transfer(inContainer, MapEnum::NONE);

        print << "Post Transfer" << EOL;
        print << "from:" << EOL;
        for (const auto& obb : from) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << "to:" << EOL;
        for (const auto& obb : inContainer) {
            print << "Key: " << enumToString(obb.first()) << " ";
            sstl::getUnfurled(obb.second())->display();
        }
        print << EOL;

        Assert::True(from.isEmpty());
        Assert::True(inContainer.getSize() == 1);
        Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::NONE))->mId == 100);

        inContainer.clear();

        Assert::True(inContainer.isEmpty());
    }
}

template <typename TContainerType>
void appendTest(const std::string& inContainerName, TAssociativeContainer<TContainerType>& inContainer) {

    using TType = typename TAssociativeContainer<TContainerType>::TValueType;

    if constexpr (std::is_copy_constructible_v<TType>) {
        {
            print << "Map Append Test" << EOL;

            inContainer.push(MapEnum::TWO, TUnfurled<TType>::template create<SObject>(5, inContainerName));
            inContainer.push(MapEnum::THREE, TUnfurled<TType>::template create<SObject>(8, inContainerName));
            inContainer.push(MapEnum::ONE, TUnfurled<TType>::template create<SObject>(1, inContainerName));

            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::TWO))->mId == 5);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::THREE))->mId == 8);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::ONE))->mId == 1);

            TMap<MapEnum, TType> from;
            from.push(MapEnum::FIVE, TUnfurled<TType>::template create<SObject>(50, inContainerName));
            from.push(MapEnum::SIX, TUnfurled<TType>::template create<SObject>(80, inContainerName));
            from.push(MapEnum::FOUR, TUnfurled<TType>::template create<SObject>(10, inContainerName));

            Assert::True(sstl::getUnfurled(from.get(MapEnum::FIVE))->mId == 50);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::SIX))->mId == 80);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::FOUR))->mId == 10);

            inContainer.append(from);

            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::FIVE))->mId == 50);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::SIX))->mId == 80);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::FOUR))->mId == 10);

            for (const auto& obb : inContainer) {
                print << "Key: " << enumToString(obb.first()) << " ";
                sstl::getUnfurled(obb.second())->display();
            }

            inContainer.clear();

            Assert::True(inContainer.isEmpty());
        }

        {
            print << "Priority Map Append Test" << EOL;

            inContainer.push(MapEnum::TWO, TUnfurled<TType>::template create<SObject>(5, inContainerName));
            inContainer.push(MapEnum::THREE, TUnfurled<TType>::template create<SObject>(8, inContainerName));
            inContainer.push(MapEnum::ONE, TUnfurled<TType>::template create<SObject>(1, inContainerName));

            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::TWO))->mId == 5);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::THREE))->mId == 8);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::ONE))->mId == 1);

            TPriorityMap<MapEnum, TType> from;
            from.push(MapEnum::FIVE, TUnfurled<TType>::template create<SObject>(50, inContainerName));
            from.push(MapEnum::SIX, TUnfurled<TType>::template create<SObject>(80, inContainerName));
            from.push(MapEnum::FOUR, TUnfurled<TType>::template create<SObject>(10, inContainerName));

            Assert::True(sstl::getUnfurled(from.get(MapEnum::FIVE))->mId == 50);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::SIX))->mId == 80);
            Assert::True(sstl::getUnfurled(from.get(MapEnum::FOUR))->mId == 10);

            inContainer.append(from);

            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::FIVE))->mId == 50);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::SIX))->mId == 80);
            Assert::True(sstl::getUnfurled(inContainer.get(MapEnum::FOUR))->mId == 10);

            for (const auto& obb : inContainer) {
                print << "Key: " << enumToString(obb.first()) << " ";
                sstl::getUnfurled(obb.second())->display();
            }

            inContainer.clear();

            Assert::True(inContainer.isEmpty());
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

void testSpan(const TSpan<MapEnum, int>& inSpan) {
    for (const auto& val : inSpan) {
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