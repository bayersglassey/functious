#ifndef _FUS_CODE_H_
#define _FUS_CODE_H_

#include "T.h"



enum fus_action_e {
    FUS_ACTION_NONE,
    FUS_ACTION_DUP, FUS_ACTION_DROP, FUS_ACTION_SWAP,
    FUS_ACTION_LITERAL,
    FUS_ACTIONS
};

union fus_codepoint_u {
    enum fus_action_e action;
    int arg;
};

struct fus_code_t {
    int refcount;
    int n_values;
    struct fus_value_t *values;
    int n_codes;
    struct fus_code_t **codes;
    int codepoints_size;
    int n_codepoints;
    union fus_codepoint_u *codepoints;
};

DECLARE_FUS_ATTACH(code)
DECLARE_FUS_DETACH(code)

void fus_code_init(struct fus_code_t *code);
void fus_code_cleanup(struct fus_code_t *code);

union fus_codepoint_u fus_codepoint_none();

int fus_code_resize_values(struct fus_code_t *code, int new_n_values);
int fus_code_resize_codes(struct fus_code_t *code, int new_n_codes);
int fus_code_resize_codepoints(struct fus_code_t *code, int new_codepoints_size);


#endif