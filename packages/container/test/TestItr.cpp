#include <iostream>
#include <vector>

#include "cppns/container/Container.h"
#include "cppns/container/Vector.h"
#include "cppns/container/MaxHeap.h"
#include "cppns/container/MinHeap.h"
#include "cppns/container/Deque.h"
#include "cppns/container/List.h"
#include "cppns/container/ForwardList.h"
#include "cppns/container/Stack.h"
#include "cppns/container/Array.h"
#include "cppns/container/Queue.h"

#include "cppns/io/core/Printer.h"

template <typename TContainerType>
void func(const TSequenceContainer<TContainerType>& inVal) {
    for (const auto& v : inVal) {
        print << "Value is: " << v << EOL;
    }
}

#define DO_TEST(x) \
    print << "-----" #x "-----" << EOL << EOL; \
    { x<int> val; val.push(1); val.push(5); val.push(2); val.push(3); func(val); } \
    print << EOL;

#define DO_ARRAY_TEST(x) \
    print << "-----" #x "-----" << EOL << EOL; \
    { x<int, 4> val; val.push(0, 1); val.push(1, 5); val.push(2, 2); val.push(3, 3); func(val); } \
    print << EOL;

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

    TForwardList test{0, 1};

    auto itr = test.begin();

    ++itr;

    return 0;
}