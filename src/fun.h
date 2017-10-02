#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include "code.h"

struct fus_fun_t {
    int refcount;
    struct fus_code_t *code;
    int n_vars;
    int n_upvals;
    struct fus_value_t *upvals;
};


#endif