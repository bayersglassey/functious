#ifndef _FUS_CODE_H_
#define _FUS_CODE_H_

#include "action.h"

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

union fus_codepoint_u fus_codepoint_none();

#endif