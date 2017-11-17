
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "nametable.h"
#include "compiler.h"
#include "runtime.h"
#include "value.h"
#include "action_info.h"



int main(int n_args, char *args[]){
    printf("Functious:\n");

    struct fus_nametable_t *nametable = fus_nametable_create();
    struct fus_action_info_t action_infos[FUS_ACTIONS];
    fus_action_infos_init(action_infos);
    struct fus_compiler_t *compiler = fus_compiler_create(action_infos, nametable);
    struct fus_runtime_t *runtime = fus_runtime_create(action_infos, nametable);

    if(nametable == NULL || compiler == NULL || runtime == NULL)return 1;

    RET_IF_NZ(fus_compiler_push_frame(compiler, '('));
    RET_IF_NZ(fus_runtime_push_frame(runtime, '(', 0, 0, compiler->frame->code));

    while(1){
        char line_buffer[200];
        char *line = fgets(line_buffer, 200, stdin);
        RET_IF_NZ(fus_compiler_compile(compiler, line));
        //if(runtime->frame->code)
        RET_IF_NZ(fus_arr_resize(runtime->frame->vars, fus_arr_len(compiler->frame->vars)));
        RET_IF_NZ(fus_arr_resize(runtime->frame->upvals, fus_arr_len(compiler->frame->upvals)));
        RET_IF_NZ(fus_runtime_run(runtime));
    }

    fus_runtime_pop_frame(runtime);
    fus_compiler_pop_frame(compiler);

    printf("OK\n");
    return 0;
}
