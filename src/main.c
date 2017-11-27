
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "vm.h"
#include "compiler.h"
#include "runtime.h"

#define FUS_VERSION_MAJOR "0"
#define FUS_VERSION_MINOR "0"
#define FUS_VERSION_PATCH "0"
#define FUS_VERSION (FUS_VERSION_MAJOR "." FUS_VERSION_MINOR "." FUS_VERSION_PATCH)

void print_help(){
    printf(
        "Functious v%s\n"
        "What to do:\n"
        "  -h  --help   Show this help\n"
        "  -R           Start REPL\n"
        "  -T           Run tests\n"
        "Arguments (after choosing what to do):\n"
        "  -d           Debug mode on\n"
        , FUS_VERSION
    );
}

int parse_vm_options(struct fus_vm_t *vm, int n_args, char *args[], int arg_i){
    for(int i = arg_i; i < n_args; i++){
        if(strcmp(args[i], "-d") == 0){
            printf("Debug mode on\n");
            vm->compiler->debug_print_step = true;
            vm->runtime->debug_print_step = true;
        }else if(strcmp(args[i], "-dc") == 0){
            printf("Debug mode on (compiler only)\n");
            vm->compiler->debug_print_step = true;
        }else if(strcmp(args[i], "-dr") == 0){
            printf("Debug mode on (runtime only)\n");
            vm->runtime->debug_print_step = true;
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }
    return 0;
}

int repl(int n_args, char *args[], int arg_i){
    printf("Functious REPL:\n");

    struct fus_vm_t *vm = fus_vm_create();
    if(vm == NULL)return 1;

    RET_IF_NZ(parse_vm_options(vm, n_args, args, arg_i));

    while(1){
        char line_buffer[200];
        char *line = (printf("> "), fgets(line_buffer, 200, stdin));

        int e = 0;
        if(e == 0)e = fus_compiler_compile(vm->compiler, line);
        if(e == 0)e = fus_arr_resize(vm->runtime->frame->vars, fus_arr_len(vm->compiler->frame->vars), true);
        if(e == 0)e = fus_runtime_run(vm->runtime);

        if(e == 1)return 1;
        else if(e != 0){
            printf("%s: %i: REPL caught error code %i\n", __func__, __LINE__, e);
        }
    }

    printf("REPL OK\n");
    return 0;
}

int run_tests(int n_args, char *args[], int arg_i){
    printf("Functious Tests:\n");

    struct fus_vm_t *vm = fus_vm_create();
    if(vm == NULL)return 1;

    RET_IF_NZ(parse_vm_options(vm, n_args, args, arg_i));

    #define RUN_TEST(expected_e, x) { \
        RET_IF_NZ(fus_vm_reset(vm)); \
        int e = (x); \
        if(e == 1){ \
            return 1; \
        }else if(e != expected_e){ \
            printf("Test failed (code %i, expected %i)\n", e, expected_e); \
            fail++; \
        }else{ \
            printf("Test OK (got expected code %i)\n", e); \
            ok++; \
        } \
    }

    int ok = 0;
    int fail = 0;

    RUN_TEST(0, fus_vm_exec(vm, "1 2 ++ 3 == %assert"));
    RUN_TEST(0, fus_vm_exec(vm, "$ 1 =.x %dup 2 =.x %drop .x 1 == %assert"));
    RUN_TEST(2, fus_vm_exec(vm, "%drop"));

    printf("\n");
    printf("Tests OK: %i/%i\n", ok, ok+fail);
    if(fail != 0){
        printf("*** Failures: %i\n", fail);
        return 2;
    }
    return 0;
}

int main(int n_args, char *args[]){

    #define DO_HELP   0
    #define DO_REPL   1
    #define DO_TESTS  2

    int do_what = DO_REPL;

    int i;
    for(i = 1; i < n_args; i++){
        if(strcmp(args[i], "-h") == 0 || strcmp(args[i], "--help") == 0){
            do_what = DO_HELP; i++; break;
        }else if(strcmp(args[i], "-R") == 0){
            do_what = DO_REPL; i++; break;
        }else if(strcmp(args[i], "-T") == 0){
            do_what = DO_TESTS; i++; break;
        }else{
            break;
        }
    }

    switch(do_what){
        case DO_REPL:
            RET_IF_NZ(repl(n_args, args, i)); break;
        case DO_TESTS:
            RET_IF_NZ(run_tests(n_args, args, i)); break;
        case DO_HELP:
        default:
            print_help(); break;
    }

    return 0;
}
