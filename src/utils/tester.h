#ifndef _FUNCTIOUS_TESTER_H_
#define _FUNCTIOUS_TESTER_H_

/*

    Based on MinUnit:

        http://www.jera.com/techinfo/jtns/jtn002.html

*/

#include <stdio.h>


#define FUNCTIOUS_TEST_ASSERT(cond, s, ...) do{ \
    if(!(cond)){ \
        fprintf(stderr, "Failed assert (" #cond ") at %s:%i\n", __FILE__, __LINE__); \
        fprintf(stderr, " -> " s "\n", ##__VA_ARGS__); \
        return -1; \
    } \
}while(0)
#define FUNCTIOUS_TEST_RUN(test) do{ \
    fprintf(stderr, "Running test %i: \"" #test "\"...\n", (test_oks + test_fails)); \
    int e = test(); if(e < 0){ test_fails++; fprintf(stderr, "Failed test \"" #test "\" at %s:%i\n", __FILE__, __LINE__); }else{ test_oks++; } \
}while(0)

#define FUNCTIOUS_TEST_SUITE_START() int test_oks=0, test_fails=0
#define FUNCTIOUS_TEST_SUITE_END() do{ \
    fprintf(stderr, "----------\nRan %i tests\nFailures: %i %s\n", \
        (test_oks + test_fails), \
        test_fails, \
        (test_fails == 0 ? "OK" : "FAIL") \
    ); \
}while(0)


#endif