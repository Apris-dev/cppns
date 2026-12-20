#include "cppns/io/core/Printer.h"
#include "cppns/container/Vector.h"
#include "cppns/util/core/ErrorHandling.h"

cppns_main() {
    print << "Hello World!" << EOL;

    TVector<int> vec;
    vec.push(50);

    print << vec[0] << EOL;

#ifdef USING_CPPNS_TEST_TEST
    constexpr bool usingTestPackage = true;
#else
    constexpr bool usingTestPackage = false;
#endif
    Assert::True(usingTestPackage, "USING_CPPNS_TEST_TEST was not defined for the cppns-test-Test package");
    return 0;
}
