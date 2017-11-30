
#include <stdio.h>

#include "util/util.h"
#include "vm.h"
#include "compiler.h"
#include "runtime.h"


int fus_repl(struct fus_vm_t *vm){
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

    return 0;
}
