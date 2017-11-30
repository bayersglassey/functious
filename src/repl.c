
#include <stdio.h>

#include "util/util.h"
#include "vm.h"
#include "value.h"
#include "compiler.h"
#include "runtime.h"

int syscall(struct fus_value_t value_in, struct fus_value_t *value_out){
    printf("SYSCALL! WHOO!\n");
    return 0;
}

int fus_repl(struct fus_vm_t *vm){
    struct fus_compiler_t *compiler = vm->compiler;
    struct fus_runtime_t *runtime = vm->runtime;

    bool quit = false;
    while(!quit){
        char line_buffer[200];
        char *line = (printf("> "), fgets(line_buffer, 200, stdin));

        fus_compiler_load(compiler, line);
        while(fus_compiler_is_compiling(compiler)){
            bool pending_syscall = false;
            int e = fus_compiler_compile(compiler);
            if(e == 1)return 1;

            if(e == 4){
                pending_syscall = true;
                e = 0;
            }

            if(e == 3){
                printf("Quitting...\n");
                return 0;
            }else if(e != 0){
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
                    RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_SYSCALL));
                    RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
                    RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_void()));

                    int action_syscall_size = 1 + runtime->action_infos[FUS_ACTION_SYSCALL].n_args;
                    int action_literal_size = 1 + runtime->action_infos[FUS_ACTION_LITERAL].n_args;
                    runtime->frame->code_index += action_syscall_size + action_literal_size;

                    struct fus_value_t value_in = fus_value_void();
                    struct fus_value_t value_out = fus_value_void();
                    RET_IF_NZ(fus_arr_pop_r(runtime->frame->stack, &value_in));
                    RET_IF_NZ(syscall(value_in, &value_out));
                    RET_IF_NZ(fus_arr_push_r(runtime->frame->stack, value_out));
                }
            }
        }
    }

    return 0;
}
