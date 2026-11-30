
#include <cassert>
#include <cstring>

#include "cppns/conversions/MemoryView.h"

#define MEMORY_TEST(x, val) \
    { \
        x v = static_cast<x>(val); \
        auto [data, size] = Memory::get(v); \
        assert(size == sizeof(x)); \
        assert(data == static_cast<const void*>(&v)); \
        assert(*static_cast<const x*>(data) == v); \
    }

#define MEMORY_STR_TEST(x, val) \
    { \
        x str = val; \
        auto [data, size] = Memory::get(str); \
        assert(size == str.size() * sizeof(x::value_type)); \
        assert(data == static_cast<const void*>(str.data())); \
        assert(std::memcmp(data, str.data(), size) == 0); \
    }

#define MEMORY_ARRAY_TEST(x, val) \
    { \
        x str[] = val; \
        auto [data, size] = Memory::get(str); \
        assert(size == sizeof(str) - sizeof(x)); \
        assert(data == static_cast<const void*>(str)); \
        assert(std::memcmp(data, str, size) == 0); \
    }

enum class MemoryTestEnum : int {
    VALUE = 42
};

struct Object {
    int i = 42;
    float f = 3.14f;
    std::string s = "test";
};

struct OtrObject {
    Object obj;
};

namespace Memory {
    static constexpr View marshal(const Object& inObject, Tag<View>) {
        View view;
        view << inObject.i;
        view << inObject.f;
        view << inObject.s;
        return view;
    }

    static constexpr View marshal(const OtrObject& inObject, Tag<View>) {
        View view;
        view << inObject.obj;
        return view;
    }
}

cppns_main() {

    MEMORY_TEST(char, 'b')
    MEMORY_TEST(unsigned char, 'b')
    MEMORY_TEST(signed char, 'b')
    MEMORY_TEST(wchar_t, 50u)
    MEMORY_TEST(char8, 50u)
    MEMORY_TEST(char16, 50u)
    MEMORY_TEST(char32, 50u)
    MEMORY_TEST(unsigned short, 50u)
    MEMORY_TEST(short, 50)
    MEMORY_TEST(unsigned int, 50u)
    MEMORY_TEST(int, 50)
    MEMORY_TEST(unsigned long, 50ul)
    MEMORY_TEST(long, 50l)
    MEMORY_TEST(unsigned long long, 50ull)
    MEMORY_TEST(long long, 50ll)
    MEMORY_TEST(float, 50.f)
    MEMORY_TEST(double, 50.0)
    MEMORY_TEST(long double, 50.0)

    MEMORY_STR_TEST(std::string, "test")
    MEMORY_STR_TEST(std::wstring, L"test")
    MEMORY_STR_TEST(std::u8string, u8"test")
    MEMORY_STR_TEST(std::u16string, u"test")
    MEMORY_STR_TEST(std::u32string, U"test")

    MEMORY_ARRAY_TEST(char, "test")
    MEMORY_ARRAY_TEST(wchar_t, L"test")
    MEMORY_ARRAY_TEST(char8, u8"test")
    MEMORY_ARRAY_TEST(char16, u"test")
    MEMORY_ARRAY_TEST(char32, U"test")

    {
        auto e = MemoryTestEnum::VALUE;
        auto [data, size] = Memory::get(e);
        assert(size == sizeof(int));
        assert(data == static_cast<const void*>(&e));
        assert(*static_cast<const int*>(data) == static_cast<int>(MemoryTestEnum::VALUE));
    }

    {
        Object obj{.i = 50, .f = 4.f, .s = "hello"};
        auto [memory] = Memory::get(obj);
        assert(memory[0].size == sizeof(int));
        assert(memory[1].size == sizeof(float));
        assert(memory[2].size == obj.s.size() * sizeof(std::string::value_type));

        assert(memory[0].data == static_cast<const void*>(&obj.i));
        assert(memory[1].data == static_cast<const void*>(&obj.f));
        assert(memory[2].data == static_cast<const void*>(obj.s.data()));

        assert(*static_cast<const int*>(memory[0].data) == obj.i);
        assert(*static_cast<const float*>(memory[1].data) == obj.f);
        assert(std::memcmp(memory[2].data, obj.s.data(), memory[2].size) == 0);
    }

    return 0;
}
