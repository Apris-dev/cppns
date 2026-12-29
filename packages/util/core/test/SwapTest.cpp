#include "cppns/io/core/Printer.h"

#include "cppns/util/core/Swap.h"

#include "TestShared.h"

cppns_main() {

    SObject obj1{0, "Hello"}; SObject obj2{1, "World"};

    print << "Pre Swap" << EOL;
    print << "Obj 1: " << obj1.mName << EOL;
    print << "Obj 2: " << obj2.mName << EOL;

    Assert::Equal(obj1.mName, "Hello");
    Assert::Equal(obj2.mName, "World");

    Swap::value(obj1, obj2);

    print << "Pre Swap" << EOL;
    print << "Obj 1: " << obj1.mName << EOL;
    print << "Obj 2: " << obj2.mName << EOL;

    Assert::Equal(obj1.mName, "World");
    Assert::Equal(obj2.mName, "Hello");

    TPair obj3{obj1, obj2};

    print << "Pre Swap" << EOL;
    print << "Obj 1: " << obj1.mName << EOL;
    print << "Obj 2: " << obj2.mName << EOL;

    Assert::Equal(obj1.mName, "World");
    Assert::Equal(obj2.mName, "Hello");

    Swap::value(obj1, obj2);

    print << "Pre Swap" << EOL;
    print << "Obj 1: " << obj1.mName << EOL;
    print << "Obj 2: " << obj2.mName << EOL;

    Assert::Equal(obj1.mName, "Hello");
    Assert::Equal(obj2.mName, "World");

    return 0;
}