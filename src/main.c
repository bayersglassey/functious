
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    while(1){
        char line_buffer[200];
        char *line = fgets(line_buffer, 200, stdin);
        struct fus_arr_t *code;

        /* TODO: compile() right now pushes & pops a frame for us.
        We should control that instead, so same frame is used for entire REPL session.
        Same thing goes for the runtime, and its frame's vars/upvals should be updated
        by those of the compiler after each compile().
        And then we're ready to have runtime.run()!.. */
        if(fus_compiler_compile(compiler, line, &code)){printf("%s: ERROR\n", __func__); break;}

        struct fus_value_t code_value = fus_value_arr();
        code_value.u.a = code;
        printf("CODE: "); fus_value_repr(stdout, nametable, code_value, 0, 0, true); printf("\n");
        fus_arr_cleanup(code);
        free(code);
    }

    return 0;
}
