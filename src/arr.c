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
    fus_repr_break(f, indent, depth);
    for(int i = 0; i < a->n_values; i++){
        if(i == 0)fus_repr_break(f, indent, depth);
        else fus_repr_separator(f, indent, depth);
        fus_value_repr(f, a->values[i], indent, depth+1, is_fusb);
        if(is_fusb)fprintf(f, " =>>");
    }
    fus_repr_tabs(f, indent, depth);
    fprintf(f, ")");
}


