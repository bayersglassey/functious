
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "obj.h"
#include "value2.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_obj_type_init(struct fus_obj_type_t *type){
    type->refcount = 0;
    type->n_sym_is = 0;
    type->sym_is = NULL;
}

void fus_obj_type_cleanup(struct fus_obj_type_t *type){
    if(type == NULL)return;
    free(type->sym_is);
    fus_obj_type_init(type);
}

DEFINE_FUS_ATTACH(obj_type)
DEFINE_FUS_DETACH(obj_type)


void fus_obj_init(struct fus_obj_t *o){
    o->refcount = 0;
    o->type = NULL;
    o->values = NULL;
}

void fus_obj_cleanup(struct fus_obj_t *o){
    if(o == NULL)return;
    free(o->values);
    fus_obj_type_detach(o->type);
    fus_obj_init(o);
}

DEFINE_FUS_ATTACH(obj)
DEFINE_FUS_DETACH(obj)


int fus_obj_type_resize(struct fus_obj_type_t *type, int new_n_sym_is){
    int diff = new_n_sym_is - type->n_sym_is;

    int *new_sym_is = realloc(type->sym_is, sizeof(*new_sym_is) * new_n_sym_is);
    if(new_sym_is == NULL)return 1;

    if(diff > 0){
        for(int j = type->n_sym_is; j < new_n_sym_is; j++){
            new_sym_is[j] = 0;
        }
    }

    type->sym_is = new_sym_is;
    type->n_sym_is = new_n_sym_is;

    return 0;
}

int fus_obj_resize(struct fus_obj_t *o, int new_n_values){
    int diff = new_n_values - o->n_values;

    struct fus_value_t *new_values = realloc(o->values, sizeof(*new_values) * new_n_values);
    if(new_values == NULL)return 1;

    if(diff > 0){
        for(int j = o->n_values; j < new_n_values; j++){
            new_values[j] = fus_value_void();
        }
    }

    o->values = new_values;
    o->n_values = new_n_values;

    return 0;
}

