#ifndef _FUS_STATE_H_
#define _FUS_STATE_H_


#include <stdio.h>

#include "state_stack.h"
#include "action_info.h"
#include "value.h"

struct fus_frame_t {
    /* stack and var_env are owned by this frame; code and upval_env are references.
     * upval_env is a "reference" in the sense that it's copied over by value, and
     * then never modified.
     * !!! The effects of that on value refcounts needs to be thought out... */
    int code_index;
    struct fus_code_t *code;
    struct fus_state_stack_t stack;
    struct fus_state_stack_t var_env;
    struct fus_state_stack_t upval_env;
};

struct fus_state_t {
    FILE *stderr;
    struct fus_nametable_t *nametable;
    struct fus_action_info_t action_infos[FUS_ACTIONS];

    int n_frames;
    int frames_size;
    struct fus_frame_t *frames;

    int n_errors;
    const char *last_error;

    // some kind of stats object...
};



void fus_frame_init(struct fus_frame_t *frame, struct fus_code_t *code, struct fus_state_stack_t *upval_env);
void fus_frame_cleanup(struct fus_frame_t *frame);
void fus_frame_print(struct fus_frame_t *frame, FILE *file);

void fus_state_init(struct fus_state_t *state, FILE *stderr, struct fus_nametable_t *nametable);
void fus_state_cleanup(struct fus_state_t *state);
void fus_state_print(struct fus_state_t *state, FILE *file);

int fus_state_push_frame(struct fus_state_t *state, struct fus_code_t *code, struct fus_state_stack_t *upval_env);

void fus_state_reset_errors(struct fus_state_t *state);

/* repr */
void fus_state_repr(FILE *f, struct fus_state_t *state, int indent, int depth, bool is_fusb);

/* signature-generated action */
int fus_state_action(struct fus_state_t *state, enum fus_action_e action, union fus_codepoint_u *args);
int fus_state_step(struct fus_state_t *state);

/* stack ops */
int fus_state_dup(struct fus_state_t *state);
int fus_state_drop(struct fus_state_t *state);
int fus_state_swap(struct fus_state_t *state);
int fus_state_nip(struct fus_state_t *state);
int fus_state_tuck(struct fus_state_t *state);
int fus_state_over(struct fus_state_t *state);

/* var/upval ops */
int fus_state_vars_resize(struct fus_state_t *state, int n_vars);
int fus_state_getvar(struct fus_state_t *state, int i);
int fus_state_setvar(struct fus_state_t *state, int i);


#define DECLARE_STATE_FUNCTIONS(FUS_T, fus_t, t_uu, uu) \
    int fus_state_push_##fus_t(struct fus_state_t *state, t_uu uu); \
    int fus_state_pop_##fus_t(struct fus_state_t *state, t_uu *uu); \
    int fus_state_is_##fus_t(struct fus_state_t *state); \

DECLARE_STATE_FUNCTIONS(VOID, void, int, v)
DECLARE_STATE_FUNCTIONS(BOOL, bool, bool, b)
DECLARE_STATE_FUNCTIONS(INT, int, int, i)
DECLARE_STATE_FUNCTIONS(SYM, sym, int, y)

/* arr ops */
int fus_state_arr_len(struct fus_state_t *state);
int fus_state_arr_push_l(struct fus_state_t *state);
int fus_state_arr_pop_l(struct fus_state_t *state);
int fus_state_arr_push_r(struct fus_state_t *state);
int fus_state_arr_pop_r(struct fus_state_t *state);


#endif