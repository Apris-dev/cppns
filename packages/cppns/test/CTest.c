#include <stdio.h>

cppns_main() {

#if USING_X64
    printf("Hello from x64");
#else
    printf("Hello from NOT x64!");
#endif

#if HAS_SSE2
    printf("Has SSE2!");
#else
    printf("Does NOT have SSE2!");
#endif

    const uint8 i = 5;

    printf("Has value: %d", i);

    return 0;
}