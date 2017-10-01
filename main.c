
#include <stdio.h>

#include "src/state.h"

int main(int n_args, char *args[]){
    int e = fus_state_test_suite();
    if(e){
        printf("\n*** TEST SUITE FAILED\n");
    }else{
        printf("\nTEST SUITE PASSED\n");
    }
    return 0;
}
