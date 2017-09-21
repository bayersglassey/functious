
#include <stdbool.h>
#include <stdio.h>

#include "value.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_init_value_int(struct fus_value_int_t *i){
    i->i = 0;
    i->bi = NULL;
}

void fus_cleanup_value_int(struct fus_value_int_t *i){
    if(i == NULL)return;
    fus_cleanup_bigint(i->bi);
    free(i->bi);
    i->bi = NULL;
    fus_init_value_int(i);
}

void fus_value_int_attach(struct fus_value_int_t *i){
    if(i->bi != NULL){
        fus_bigint_attach(i->bi);
    }
}

struct fus_value_int_t *fus_value_int_detach(struct fus_value_int_t *i){
    if(i->bi != NULL){
        i->bi = fus_bigint_detach(i->bi);
    }
    return i;
}



/***********
 * DISPLAY *
 ***********/


/*****************************
 * SETTING TO SPECIFIC VALUE *
 *****************************/

int fus_value_int_set_int(struct fus_value_int_t *i, int ii){
    fus_cleanup_value_int(i);
    i->i = ii;
}

int fus_value_int_set_bigint(struct fus_value_int_t *i, struct fus_bigint_t *bi){
    fus_cleanup_value_int(i);
    i->bi = bi;
}


