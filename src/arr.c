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

void fus_arr_repr(FILE *f, struct fus_arr_t *a, int indent, int depth, bool is_fusb){
    fprintf(f, is_fusb? "('": "'(");
    if(a != NULL){
        for(int i = 0; i < a->n_values; i++){
            if(i == 0)fus_repr_break(f, indent, depth);
            else fus_repr_separator(f, indent, depth);
            fus_value_repr(f, a->values[i], indent, depth+1, is_fusb);
            if(is_fusb)fprintf(f, " =>>");
        }
        if(a->n_values > 0)fus_repr_break(f, indent, depth);
    }
    fus_repr_tabs(f, indent, depth);
    fprintf(f, ")");
}



/*
 * NOTE: The following methods are completely unsafe.
 * They check for out-of-memory errors, but don't check array bounds, NULLs, etc.
 * Where should such checks go?
 * In the value methods? So we want fus_value_arr_get, etc?..
 * Or in the state methods? So fus_state_arr_get?..
 * (Otherwise where would we put the error messages etc.)
 */

void fus_arr_get(struct fus_arr_t *a, int i, struct fus_value_t *value_ptr){
    *value_ptr = a->values[i];
    fus_value_attach(*value_ptr, 1);
}

void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value){
    a->values[i] = value;
    fus_value_attach(value, 1);
}



/*
 * NOTE: In the following 2 methods, fus_arr_resize_values is resizing a->values_size,
 * and we're assuming that values_size is the same as n_values.
 * The whole thing's a bit of a mess, and we need to make some new resizing functions
 * specifically for "n_values"...
 * Better yet, we need to get the values_size/start/end system working (no n_values).
 */

int fus_arr_push_r(struct fus_arr_t *a, struct fus_value_t value){
    int old_n_values = a->n_values;
    int new_n_values = old_n_values + 1;
    if(fus_arr_resize_values(a, new_n_values))return 1;
    a->n_values = new_n_values;
    fus_arr_set(a, new_n_values - 1, value);
    return 0;
}

int fus_arr_pop_r(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    int old_n_values = a->n_values;
    int new_n_values = old_n_values - 1;
    fus_arr_get(a, old_n_values - 1, value_ptr);
    if(fus_arr_resize_values(a, new_n_values)){
        return 1;
    }
    a->n_values = new_n_values;
    return 0;
}

