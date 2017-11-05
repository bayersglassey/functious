#ifndef _FUS_CODE_H_
#define _FUS_CODE_H_

enum fus_action_e {
    FUS_ACTION_NONE,

    FUS_ACTION_MKVOID, FUS_ACTION_MKBOOL, FUS_ACTION_MKINT, FUS_ACTION_MKSYM, FUS_ACTION_MKARR,
    FUS_ACTION_ISVOID, FUS_ACTION_ISBOOL, FUS_ACTION_ISINT, FUS_ACTION_ISSYM,

    FUS_ACTION_GETVAR, FUS_ACTION_GETUPVAL, FUS_ACTION_SETVAR,

    FUS_ACTION_DUP, FUS_ACTION_DROP, FUS_ACTION_SWAP,
    FUS_ACTION_NIP, FUS_ACTION_TUCK, FUS_ACTION_OVER,

    FUS_ACTION_INT_LITERAL, FUS_ACTION_INT_ADD,

    FUS_ACTION_ARR_LEN,
    FUS_ACTION_ARR_PUSH_L, FUS_ACTION_ARR_POP_L, FUS_ACTION_ARR_PUSH_R, FUS_ACTION_ARR_POP_R,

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

union fus_codepoint_u fus_codepoint_none();

#endif