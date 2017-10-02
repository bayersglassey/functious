#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "fun.h"
#include "code.h"
#include "value.h"


/*********************
 * MEMORY MANAGEMENT *
 *********************/


void fus_fun_init(struct fus_fun_t *f){
    f->refcount = 0;
    f->code = NULL;
    f->n_vars = 0;
    f->n_upvals = 0;
    f->upvals = NULL;
}

void fus_fun_cleanup(struct fus_fun_t *f){
    if(f == NULL)return;
    fus_code_cleanup(f->code);
    free(f->upvals);
    fus_fun_init(f);
}

