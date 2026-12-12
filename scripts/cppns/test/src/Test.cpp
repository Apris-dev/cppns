#include <iostream>
#include <cassert>

#include "cppns/io/core/Printer.h"
#include "cppns/container/Vector.h"

cppns_main() {
    print << "Hello World!" << EOL;

    TVector<int> vec;
    vec.push(50);

    print << vec[0] << EOL;

#ifdef USING_CPPNS_TEST_TEST
    assert(true);
#else
    assert(false);
#endif
    return 0;
}
