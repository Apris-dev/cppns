#include <iostream>
#include <cassert>

cppns_main() {
    std::cout << "Hello World!" << std::endl;

#ifdef USING_CPPNS_TEST_TEST
    assert(true);
#else
    assert(false);
#endif
    return 0;
}
