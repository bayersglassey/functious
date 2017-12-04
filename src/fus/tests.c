
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "vm.h"
#include "compiler.h"
#include "runtime.h"
#include "tests.h"

int fus_run_tests(struct fus_vm_t *vm){

    #define RUN_TEST(expected_e, x) { \
        RET_IF_NZ(fus_vm_reset(vm)); \
        int e = (x); \
        int stack_size = fus_arr_len(vm->runtime->frame->stack); \
        if(e == 1){ \
            return 1; \
        }else if(e != expected_e){ \
            printf("Test failed (code %i, expected %i)\n", e, expected_e); \
            fail++; \
        }else if(expected_e == 0 && stack_size != 0){ \
            printf("Test failed (got expected code %i, but stack wasn't empty - size was %i)\n", expected_e, stack_size); \
            fail++; \
        }else{ \
            printf("Test OK (got expected code %i)\n", e); \
            ok++; \
        } \
    }

    #define TEST_TITLE(title) {printf("\n * " title " *\n");}

    int ok = 0;
    int fail = 0;

    TEST_TITLE("stack ops");
    RUN_TEST(0, fus_vm_exec(vm, "1 %dup 1 == %assert 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 %drop"));
    RUN_TEST(2, fus_vm_exec(vm, "%drop"));
    RUN_TEST(2, fus_vm_exec(vm, "%drop 1"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 %swap 1 == %assert 2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 %nip 2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 %tuck 2 == %assert 1 == %assert 2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 %over 1 == %assert 2 == %assert 1 == %assert"));

    TEST_TITLE("arithmetic");
    RUN_TEST(0, fus_vm_exec(vm, "1 + +1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 - -1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 ++ 3 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "3 2 -- 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "+2 +3 ** +6 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "-2 +3 ** -6 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "+2 -3 ** -6 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "-2 -3 ** +6 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "+7 +3 %over %over // +2 == %assert %% +1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "+7 -3 %over %over // -2 == %assert %% +1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "-7 +3 %over %over // -3 == %assert %% +2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "-7 -3 %over %over // +3 == %assert %% +2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 <   %assert 2 1 < ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 > ! %assert 2 1 >   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 <=   %assert 2 1 <= ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 >= ! %assert 2 1 >=   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 == ! %assert 1 1 ==   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "1 2 !=   %assert 1 1 != ! %assert"));

    TEST_TITLE("boolean logic");
    RUN_TEST(0, fus_vm_exec(vm, "%true  %true  &&   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%false %true  && ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%true  %false && ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%false %false && ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%true  %true  ||   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%false %true  ||   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%true  %false ||   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%false %false || ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%true  %true  %bool.eq %assert %true  %false %bool.eq ! %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "%false %false %bool.eq %assert %false %true  %bool.eq ! %assert"));

    TEST_TITLE("sym ops");
    RUN_TEST(0, fus_vm_exec(vm, "`x `x %sym.eq   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "`y `y %sym.eq   %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "`x `y %sym.eq ! %assert"));

    TEST_TITLE("arr ops");
    RUN_TEST(0, fus_vm_exec(vm, "'() %len 0 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1 1 1) %len 3 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'() << %is_err %assert %is_err %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'() >> %is_err %assert %is_err %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'() 1 =<< %len 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'() 1 =>> %len 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1 2 3) << %nip 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1 2 3) >> %nip 3 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1 2) << %nip 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1 2) >> %nip 2 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1) 2 =<< << 2 == %assert << 1 == %assert %drop"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1) 2 =>> >> 2 == %assert >> 1 == %assert %drop"));

    TEST_TITLE("obj ops");
    RUN_TEST(0, fus_vm_exec(vm, "$ .x %is_err %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "$ 1 =.x .x 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "$ 1 =.x 2 =.y 3 =.x %dup .x 3 == %assert .y 2 == %assert"));

    TEST_TITLE("copy-on-write");
    RUN_TEST(0, fus_vm_exec(vm, "$ 1 =.x %dup 2 =.x %drop .x 1 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "'(1) %dup 2 =>> %len 2 == %assert %len 1 == %assert"));

    TEST_TITLE("err ops");
    RUN_TEST(0, fus_vm_exec(vm, "%err %is_err %assert"));

    printf("\n");
    printf("Tests OK: %i/%i\n", ok, ok+fail);
    if(fail != 0){
        printf("*** Failures: %i\n", fail);
        return 2;
    }
    return 0;
}
