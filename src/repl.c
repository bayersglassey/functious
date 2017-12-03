
#include <stdio.h>
#include <string.h>

#include "util/util.h"
#include "vm.h"
#include "value.h"
#include "arr.h"
#include "lib_std.h"


/* lazy... get a real getline(), please */
#define BUFSIZE 200


int repl_syscall(struct fus_vm_t *vm, struct fus_value_t value_in, struct fus_value_t *value_out){
    if(value_in.type != FUS_TYPE_ARR){
        fprintf(stderr, "%s: %i: Expected type [a], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
        return 2;
    }
    struct fus_arr_t *a_in = value_in.u.a;
    const char *expected_signature = "y*";
    if(!fus_arr_match_signature(a_in, 2, expected_signature, true)){
        fprintf(stderr, "%s: %i: Signature mismatch. ", __func__, __LINE__);
        fprintf(stderr, "Expected: [%s] Found: [", expected_signature);
        fus_arr_print_signature(stderr, a_in);
        fprintf(stderr, "]\n");
        return 2;
    }
    struct fus_value_t call_value = fus_arr_get(a_in, 0);
    struct fus_value_t arg_value = fus_arr_get(a_in, 1);
    int call_y = call_value.u.y;
    return fus_lib_std_call(vm->nametable, vm->action_infos, call_y, arg_value, value_out);
}

int fus_repl(struct fus_vm_t *vm){
    struct fus_compiler_t *compiler = vm->compiler;
    struct fus_runtime_t *runtime = vm->runtime;

    RET_IF_NZ(fus_vm_exec(vm, FUS_LIB_STD_LIBCODE));

    bool quit = false;
    while(!quit){
        char line[BUFSIZE];
        printf("> ");
        if(fgets(line, BUFSIZE, stdin) == NULL)return 1;

        fus_compiler_load(compiler, line);
        while(fus_compiler_is_compiling(compiler)){
            bool pending_syscall = false;
            int e = fus_compiler_compile(compiler);
            if(e == 1 || e == 3)return e;

            if(e == 4){
                pending_syscall = true;
                e = 0;
            }

            if(e != 0){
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
                if(pending_syscall){
                    if(fus_arr_len(runtime->frame->stack) == 0){
                        printf("%s: %i: Can't call on an empty stack\n", __func__, __LINE__);
                    }
                    struct fus_value_t value_in = fus_arr_get_last(runtime->frame->stack);
                    struct fus_value_t value_out = fus_value_void();

                    e = repl_syscall(vm, value_in, &value_out);
                    if(e == 1)return e;
                    else if(e == 3){
                        return value_out.u.i;
                    }else if(e != 0){
                        printf("%s: %i: REPL caught syscall error code %i\n", __func__, __LINE__, e);
                    }

                    RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_SYSCALL));
                    RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
                    RET_IF_NZ(fus_compiler_push_value(compiler, value_out));
                }
            }
        }
    }

    return 0;
}
