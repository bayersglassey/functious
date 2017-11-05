
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "state.h"
#include "code.h"
#include "value.h"
#include "nametable.h"



#define FUS_STATE_VERBOSE_TEST 2



/******************
 * TEST UTILITIES *
 ******************/

void fus_state_test_title(const char *title){
#if FUS_STATE_VERBOSE_TEST >= 2
    printf("\n");
    printf("# %s:\n", title);
#endif
}


#define TEST_POP(FUSTYPE, CTYPE, fmt, expected) { \
    int e; CTYPE i; \
    e=fus_state_pop_##FUSTYPE(&state, &i); \
    printf("%i POPPED " #FUSTYPE ": " fmt " EXPECTED: %i   ", e, i, expected); \
    if(e || i != expected){printf("*** FAIL\n"); return 1;} \
    else{printf("OK\n");} \
} \

#define TEST_POP_FAIL(CTYPE, FUSTYPE) { \
    int e; CTYPE i; \
    e=fus_state_pop_##FUSTYPE(&state, &i); \
    printf("%i POPPED " #FUSTYPE " EXPECTED ERR CODE 2   ", e); \
    if(e != 2){printf("*** FAIL\n"); return 1;} \
    else{printf("OK\n");} \
    fus_state_reset_errors(&state); \
} \

#define TEST_SIGNATURE(s) { \
    printf("MATCHED STACK ["); \
    fus_state_stack_print_signature(stdout, &frame->stack); \
    printf("] AGAINST [%s]   ", s); \
    if(!fus_state_stack_match_signature(&frame->stack, strlen(s), s)){printf("*** FAIL\n"); return 1;} \
    else{printf("OK\n");} \
} \


/**************
 * TEST SUITE *
 **************/

int fus_state_test_suite1(){
    struct fus_nametable_t *nametable = fus_nametable_create();
    struct fus_state_t state;

    fus_state_init(&state, stderr, nametable);
    fus_state_push_frame(&state, NULL, NULL);

    struct fus_frame_t *frame = &state.frames[0];

    #if FUS_STATE_VERBOSE_TEST >= 1
        printf("### STATE TEST\n");
    #endif

    fus_state_test_title("push/pop various values");

    fus_state_push_int(&state, 1);
    fus_state_push_int(&state, 2);
    fus_state_push_bool(&state, true);
    fus_state_push_bool(&state, false);
    fus_state_push_void(&state, 0);
    fus_state_push_int(&state, 3);

    fus_state_repr(stdout, &state, 2, 0, true); printf("\n");
    TEST_SIGNATURE("iibbvi");

    TEST_POP(int, int, "%i", 3);
    TEST_POP(void, int, "%i", 0);
    TEST_POP(bool, bool, "%i", false);
    TEST_POP(bool, bool, "%i", true);
    TEST_POP(int, int, "%i", 2);
    TEST_POP(int, int, "%i", 1);
    TEST_POP_FAIL(int, int);
    TEST_SIGNATURE("");


    fus_state_test_title("is_ various values");

    fus_state_push_void(&state, 0);
    fus_state_is_void(&state);
    TEST_POP(bool, bool, "%i", true);

    fus_state_push_int(&state, 5);
    fus_state_is_void(&state);
    TEST_POP(bool, bool, "%i", false);


    fus_state_test_title("variables");

    fus_state_vars_resize(&state, 2);
    /* TODO: Add tests for when not resized enough.
     * ...in general, make sure behaviour after these errors is known,
     * and that we can recover from such errors (and therefore include tests for them).
     */

    fus_state_push_int(&state, 3);
    fus_state_push_int(&state, 4);
    fus_state_push_int(&state, 5);
    fus_state_setvar(&state, 0);
    fus_state_setvar(&state, 1);
    TEST_POP(int, int, "%i", 3);
    TEST_POP_FAIL(int, int);
    fus_state_getvar(&state, 0);
    fus_state_getvar(&state, 0);
    fus_state_getvar(&state, 1);
    TEST_POP(int, int, "%i", 4);
    TEST_POP(int, int, "%i", 5);
    TEST_POP(int, int, "%i", 5);
    TEST_POP_FAIL(int, int);


    fus_state_test_title("arrays");

    fus_state_action(&state, FUS_ACTION_MKARR, NULL);

    fus_state_push_int(&state, 99);
    fus_state_arr_push_r(&state);
    fus_state_push_int(&state, 66);
    fus_state_arr_push_r(&state);
    fus_state_push_int(&state, 34);
    fus_state_arr_push_r(&state);

    fus_state_push_int(&state, 11);
    fus_state_arr_push_l(&state);
    fus_state_push_int(&state, 2);
    fus_state_arr_push_l(&state);

    // TODO: Add "copy" or whatever it will be called, and then the
    // following won't be an infinite loop:
    //
    // fus_state_dup(&state);
    // fus_state_arr_push_r(&state);

    fus_state_repr(stdout, &state, 2, 0, true); printf("\n");
    TEST_SIGNATURE("a");

    fus_state_dup(&state);
    fus_state_arr_len(&state);
    TEST_POP(int, int, "%i", 5);

    fus_state_arr_pop_l(&state);
    TEST_POP(int, int, "%i", 2);
    fus_state_arr_pop_l(&state);
    TEST_POP(int, int, "%i", 11);

    fus_state_arr_pop_r(&state);
    TEST_POP(int, int, "%i", 34);
    fus_state_arr_pop_r(&state);
    TEST_POP(int, int, "%i", 66);
    fus_state_arr_pop_r(&state);
    TEST_POP(int, int, "%i", 99);


    fus_state_test_title("fus_state_print at exit");
    fus_state_print(&state, stdout); printf("\n");

    fus_state_cleanup(&state);
    fus_nametable_destroy(nametable);

    return 0;
}

int fus_state_test_suite2(){
    struct fus_nametable_t *nametable = fus_nametable_create();
    struct fus_state_t state;
    fus_state_init(&state, stderr, nametable);

    struct fus_code_t code;
    fus_code_init(&code);
    fus_state_push_frame(&state, &code, NULL);

    fus_state_test_title("code");

    fus_code_push_action(&code, FUS_ACTION_MKINT);
    fus_code_push_arg(&code, 5);
    fus_state_step(&state);

    fus_code_push_action(&code, FUS_ACTION_MKINT);
    fus_code_push_arg(&code, 8);
    fus_state_step(&state);

    fus_code_push_action(&code, FUS_ACTION_INT_ADD);
    fus_state_step(&state);

    fus_code_push_action(&code, FUS_ACTION_PRINT_STACK);
    fus_state_step(&state);

    return 0;
}

int fus_state_test_suite(){
    RET_IF_NZ(fus_state_test_suite1());
    RET_IF_NZ(fus_state_test_suite2());
    return 0;
}


