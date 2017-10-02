
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "obj.h"
#include "value.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/



void fus_obj_type_init(struct fus_obj_type_t *type){
    type->refcount = 0;
    type->n_ys = 0;
    type->ys = NULL;
}

void fus_obj_type_cleanup(struct fus_obj_type_t *type){
    if(type == NULL)return;
    free(type->ys);
    fus_obj_type_init(type);
}




void fus_obj_init(struct fus_obj_t *o){
    o->refcount = 0;
    o->type = NULL;
    o->values = NULL;
}

void fus_obj_cleanup(struct fus_obj_t *o){
    if(o == NULL)return;
    free(o->values);
    fus_obj_type_detach(o->type, 1);
    fus_obj_init(o);
}

