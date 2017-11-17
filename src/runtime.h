#ifndef _FUS_RUNTIME_H_
#define _FUS_RUNTIME_H_


#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "arr.h"

struct fus_runtime_t {
    struct fus_nametable_t *nametable;
    struct fus_action_info_t *action_infos;
    struct fus_runtime_frame_t *frame;
};

struct fus_runtime_frame_t {
    char type;
    struct fus_runtime_frame_t *parent;
    struct fus_arr_t *vars;
    struct fus_arr_t *upvals;
    struct fus_arr_t *stack;
    struct fus_arr_t *code;
    int code_index;
};


struct fus_runtime_t *fus_runtime_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable);
int fus_runtime_push_frame(struct fus_runtime_t *runtime, char type, struct fus_arr_t *upvals, int n_vars, struct fus_arr_t *code);
void fus_runtime_pop_frame(struct fus_runtime_t *runtime);
int fus_runtime_step(struct fus_runtime_t *runtime);
int fus_runtime_run(struct fus_runtime_t *runtime);

#endif