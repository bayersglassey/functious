

/*
    An extremely simple runtime which only supports running lambda templates.
    No REPL or anything fancy like that.
*/

#include <stdlib.h>
#include <stdio.h>

#include "value.h"
#include "arr.h"
#include "obj.h"
#include "runtime.h"
#include "action_info.h"



/* MEM MGMT */

struct fus_runtime_t *fus_runtime_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;

    runtime->action_infos = action_infos;
    runtime->nametable = nametable;
    runtime->frame = NULL;

    return runtime;
}

int fus_runtime_push_frame(struct fus_runtime_t *runtime, int n_vars, int n_upvals, struct fus_arr_t *code){
    struct fus_runtime_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->parent = runtime->frame;
    new_frame->vars = fus_arr_create(n_vars);
    new_frame->upvals = fus_arr_create(n_upvals);
    new_frame->stack = fus_arr_create(0);
    new_frame->code = code;
    new_frame->code_index = 0;

    if(new_frame->vars == NULL || new_frame->upvals == NULL || new_frame->stack == NULL){
        free(new_frame->vars);
        free(new_frame->upvals);
        free(new_frame->stack);
        free(new_frame);
        return 1;
    }

    runtime->frame = new_frame;
    return 0;
}

void fus_runtime_pop_frame(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *old_frame = runtime->frame;

    fus_arr_cleanup(old_frame->vars);
    fus_arr_cleanup(old_frame->upvals);
    fus_arr_cleanup(old_frame->stack);

    free(old_frame->vars);
    free(old_frame->upvals);
    free(old_frame->stack);
    free(old_frame);

    runtime->frame = old_frame->parent;
}


