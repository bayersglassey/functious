#ifndef _FUS_STATE_H_
#define _FUS_STATE_H_


#include <stdio.h>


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

/* arr ops */
int fus_state_arr_len(struct fus_state_t *state);
int fus_state_arr_push_l(struct fus_state_t *state);
int fus_state_arr_pop_l(struct fus_state_t *state);
int fus_state_arr_push_r(struct fus_state_t *state);
int fus_state_arr_pop_r(struct fus_state_t *state);


#endif