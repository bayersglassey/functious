#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include "code.h"
#include "T.h"


struct fus_fun_t {
    int refcount;
    struct fus_code_t *code;
    int n_vars;
    int n_upvals;
    struct fus_value_t *upvals;
};



DECLARE_FUS_ATTACH(fun)
DECLARE_FUS_DETACH(fun)

void fus_fun_init(struct fus_fun_t *f);
void fus_fun_cleanup(struct fus_fun_t *f);


#endif