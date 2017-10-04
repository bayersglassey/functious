
#include <stdio.h>

#include "state_test.h"

int main(int n_args, char *args[]){
    int n_fails = 0;
    int n_total = 0;

    n_total++; n_fails += fus_state_test_suite();

    if(n_fails > 0){
        printf("\n*** WARNING: Not all tests passed! (%i suites failed of %i total)\n", n_fails, n_total);
    }else{
        printf("\nAll tests OK! (%i suites total)\n", n_total);
    }
    return 0;
}
