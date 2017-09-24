#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "err.h"
#include "value2.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_err_init(struct fus_err_t *e){
    e->refcount = 0;
}

void fus_err_cleanup(struct fus_err_t *e){
    if(e == NULL)return;
    fus_err_init(e);
}


DEFINE_FUS_ATTACH(err)
DEFINE_FUS_DETACH(err)
