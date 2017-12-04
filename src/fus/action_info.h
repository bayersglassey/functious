#ifndef _FUS_ACTION_INFO_H_
#define _FUS_ACTION_INFO_H_

#include <stdio.h>
#include <stdbool.h>

#include "runtime.h"
#include "value.h"


enum fus_action_e {
    FUS_ACTION_NONE,

    FUS_ACTION_LITERAL, FUS_ACTION_MKLAMBDA, FUS_ACTION_MKARR, FUS_ACTION_MKOBJ, FUS_ACTION_MKERR,
    FUS_ACTION_IF, FUS_ACTION_CALL, FUS_ACTION_MKARR_CALL,

    FUS_ACTION_TAG,

    FUS_ACTION_IS_ERR,

    FUS_ACTION_GETVAR, FUS_ACTION_GETUPVAL, FUS_ACTION_SETVAR,

    FUS_ACTION_DUP, FUS_ACTION_DROP, FUS_ACTION_SWAP,
    FUS_ACTION_NIP, FUS_ACTION_TUCK, FUS_ACTION_OVER,

    FUS_ACTION_APPLY, FUS_ACTION_SYSCALL,

    FUS_ACTION_POS, FUS_ACTION_NEG,
    FUS_ACTION_ADD, FUS_ACTION_SUB, FUS_ACTION_MUL, FUS_ACTION_DIV, FUS_ACTION_MOD, FUS_ACTION_POW,

    FUS_ACTION_EQ, FUS_ACTION_NE,
    FUS_ACTION_LT, FUS_ACTION_LE, FUS_ACTION_GT, FUS_ACTION_GE,

    FUS_ACTION_NOT, FUS_ACTION_AND, FUS_ACTION_OR, FUS_ACTION_BOOL_EQ,

    FUS_ACTION_SYM_EQ,

    FUS_ACTION_ARR_LEN,
    FUS_ACTION_ARR_PUSH_L, FUS_ACTION_ARR_POP_L, FUS_ACTION_ARR_PUSH_R, FUS_ACTION_ARR_POP_R,

    FUS_ACTION_STR_LEN, FUS_ACTION_STR_CONCAT,

    FUS_ACTION_OBJ_GET, FUS_ACTION_OBJ_SET,

    FUS_ACTION_PRINT, FUS_ACTION_PRINT_STACK, FUS_ACTION_ASSERT, FUS_ACTION_BREAKPOINT,

    FUS_ACTIONS
};

struct fus_runtime_t;
typedef int fus_action_callback_f(struct fus_runtime_t *runtime, struct fus_value_t *ins, struct fus_value_t *outs, struct fus_value_t *args);


struct fus_action_info_t {
    const char *name;
    const char *token;
    bool sym_suffixed;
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