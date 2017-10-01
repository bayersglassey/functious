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


DEFINE_FUS_ATTACH(fun)
DEFINE_FUS_DETACH(fun)


int fus_fun_resize(struct fus_fun_t *f, int new_n_upvals){
    int diff = new_n_upvals - f->n_upvals;

    struct fus_value_t *new_upvals = realloc(f->upvals, sizeof(*new_upvals) * new_n_upvals);
    if(new_upvals == NULL)return 1;

    if(diff > 0){
        for(int j = f->n_upvals; j < new_n_upvals; j++){
            new_upvals[j] = fus_value_void(0);
        }
    }

    f->upvals = new_upvals;
    f->n_upvals = new_n_upvals;

    return 0;
}

