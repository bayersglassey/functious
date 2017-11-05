#ifndef _FUS_ACTION_INFO_H_
#define _FUS_ACTION_INFO_H_

#include "value.h"


struct fus_state_t;
struct fus_frame_t;

typedef int fus_action_callback_f(struct fus_state_t *state, struct fus_frame_t *frame,
    struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args);


struct fus_action_info_t {
    const char *name;
    const char *token;
    int signature_in_len;
    const char *signature_in;
    int signature_out_len;
    const char *signature_out;
    int n_args;
    fus_action_callback_f *callback;
};


void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]);
void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]);
void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info);

#endif