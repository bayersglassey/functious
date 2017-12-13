#ifndef _FUS_RUNTIME_H_
#define _FUS_RUNTIME_H_


#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "arr.h"

#define FUS_MAX_ACTION_INS 3


struct fus_runtime_t {
    struct fus_nametable_t *nametable;
    struct fus_action_info_t *action_infos;
    struct fus_runtime_frame_t *frame;
    bool debug_print_step;
    bool debug_paused;
};

struct fus_runtime_frame_t {
    struct fus_runtime_frame_t *parent;
    struct fus_arr_t *vars;
    struct fus_arr_t *stack;

    /* callstack is an arr of arr like: '(code code code...) */
    struct fus_arr_t *callstack;
};


struct fus_action_info_t;
struct fus_runtime_t *fus_runtime_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable);
int fus_runtime_push_frame_detailed(struct fus_runtime_t *runtime,
    struct fus_arr_t *callstack, struct fus_arr_t *stack, struct fus_arr_t *vars
);
int fus_runtime_push_frame(struct fus_runtime_t *runtime, struct fus_arr_t *code);
int fus_runtime_pop_frame(struct fus_runtime_t *runtime);

int fus_runtime_push_code(struct fus_runtime_t *runtime, struct fus_arr_t *code);
int fus_runtime_pop_code(struct fus_runtime_t *runtime);
struct fus_arr_t *fus_runtime_frame_get_code(struct fus_runtime_frame_t *frame);

int fus_runtime_step(struct fus_runtime_t *runtime);
bool fus_runtime_is_running(struct fus_runtime_t *runtime);
int fus_runtime_run(struct fus_runtime_t *runtime);

#endif