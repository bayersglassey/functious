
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
        "  -f           Load file\n"
        "  -d           Debug mode on\n"
        "  -dc          Debug mode on (compiler only)\n"
        "  -dr          Debug mode on (runtime only)\n"
        , FUS_VERSION
    );
}

char *load_file(const char *filename){
    FILE *f = fopen(filename, "r");
    long f_size;
    char *f_buffer;
    size_t n_read_bytes;
    if(f == NULL){
        fprintf(stderr, "Could not open file: %s\n", filename);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    f_buffer = malloc(f_size + 1);
    if(f_buffer == NULL){
        fprintf(stderr, "Could not allocate buffer for file: %s (%li bytes)\n", filename, f_size);
        fclose(f);
        return NULL;
    }
    n_read_bytes = fread(f_buffer, 1, f_size, f);
    fclose(f);
    return f_buffer;
}

int parse_vm_options(struct fus_vm_t *vm, int n_args, char *args[], int arg_i){
    for(int i = arg_i; i < n_args; i++){
        if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *buffer = load_file(filename);
            if(buffer == NULL)return 1;
            fus_vm_exec(vm, buffer);
            free(buffer);
        }else if(strcmp(args[i], "-d") == 0){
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

    struct fus_compiler_t *compiler = vm->compiler;
    struct fus_runtime_t *runtime = vm->runtime;

    bool quit = false;
    while(!quit){
        char line_buffer[200];
        char *line = (printf("> "), fgets(line_buffer, 200, stdin));

        fus_compiler_load(compiler, line);
        while(fus_compiler_is_compiling(compiler)){
            int e = fus_compiler_compile(compiler);
            if(e == 1)return 1;
            else if(e != 0){
                printf("%s: %i: REPL caught compiler error code %i\n", __func__, __LINE__, e);
            }else{
                RET_IF_NZ(fus_arr_resize(runtime->frame->vars, fus_arr_len(compiler->frame->vars), true));
                while(fus_runtime_is_running(runtime)){
                    int e = fus_runtime_run(runtime);
                    if(e == 1)return 1;
                    else if(e != 0){
                        printf("%s: %i: REPL caught runtime error code %i\n", __func__, __LINE__, e);
                    }
                }
            }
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
