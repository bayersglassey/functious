#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "arr.h"
#include "value.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_arr_init(struct fus_arr_t *a){
    a->refcount = 0;
    a->values_size = 0;
    a->n_values = 0;
    a->values = NULL;
}

void fus_arr_cleanup(struct fus_arr_t *a){
    if(a == NULL)return;
    free(a->values);
    fus_arr_init(a);
}


