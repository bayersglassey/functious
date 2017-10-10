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
    a->values_start = 0;
    a->values_end = 0;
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
        for(int i = a->values_start; i < a->values_end; i++){
            if(i == a->values_start)fus_repr_break(f, indent, depth);
            else fus_repr_separator(f, indent, depth);
            fus_value_repr(f, a->values[i], indent, depth+1, is_fusb);
            if(is_fusb)fprintf(f, " =>>");
        }
        if(a->values_end - a->values_start > 0)fus_repr_break(f, indent, depth);
    }
    fus_repr_tabs(f, indent, depth);
    fprintf(f, ")");
}

void fus_arr_debug_repr(FILE *f, struct fus_arr_t *a, int indent, int depth, bool is_fusb){
    fprintf(f, is_fusb? "('": "'(");
    if(a != NULL){
        for(int i = 0; i < a->values_size; i++){
            if(i == 0)fus_repr_break(f, indent, depth);
            else fus_repr_separator(f, indent, depth);
            fus_value_repr(f, a->values[i], indent, depth+1, is_fusb);
            if(is_fusb)fprintf(f, " =>>");
        }
        if(a->values_size > 0)fus_repr_break(f, indent, depth);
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

void fus_arr_len(struct fus_arr_t *a, int *len_ptr){
    *len_ptr = a->values_end - a->values_start;
}

void fus_arr_get(struct fus_arr_t *a, int i, struct fus_value_t *value_ptr){
    *value_ptr = a->values[a->values_start + i];
    fus_value_attach(*value_ptr, 1);
}

void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value){
    a->values[a->values_start + i] = value;
    fus_value_attach(value, 1);
}




int fus_arr_resize_values_start(struct fus_arr_t *a, int new_values_start){
    int diff = new_values_start - a->values_start;

    if(diff > 0){
        for(int i = a->values_start; i < new_values_start; i++){
            fus_value_detach(a->values[i], 1);
        }
    }

    if(new_values_start < 0){
        int new_values_size = a->values_size == 0? 1: a->values_size * 2;
        while(new_values_start < a->values_size - new_values_size)new_values_size *= 2;

        int delta_values_size = new_values_size - a->values_size;
        if(fus_arr_resize_values(a, new_values_size))return 1;

        // shift entire array over
        new_values_start += delta_values_size;
        a->values_start += delta_values_size;
        a->values_end += delta_values_size;

        for(int i = a->values_size - 1; i >= a->values_start; i--){
            a->values[i] = a->values[i-delta_values_size];
        }
        for(int i = 0; i < a->values_start; i++){
            a->values[i] = fus_value_void(0);
        }

        a->values_start = new_values_start;
    }else{

        if(diff < 0){
            for(int i = new_values_start; i < a->values_start; i++){
                a->values[i] = fus_value_void(0);
            }
        }

        a->values_start = new_values_start;
    }

    return 0;
}

int fus_arr_resize_values_end(struct fus_arr_t *a, int new_values_end){
    int diff = new_values_end - a->values_end;

    if(diff < 0){
        for(int i = new_values_end; i < a->values_end; i++){
            fus_value_detach(a->values[i], 1);
        }
    }

    if(a->values_size < new_values_end){
        int new_values_size = a->values_size == 0? 1: a->values_size * 2;
        while(new_values_size < new_values_end)new_values_size *= 2;

        if(fus_arr_resize_values(a, new_values_size))return 1;
    }

    if(diff > 0){
        for(int i = a->values_end; i < new_values_end; i++){
            a->values[i] = fus_value_void(0);
        }
    }

    a->values_end = new_values_end;

    return 0;
}




int fus_arr_push_l(struct fus_arr_t *a, struct fus_value_t value){
    if(fus_arr_resize_values_start(a, a->values_start-1))return 1;
    fus_arr_set(a, 0, value);
    return 0;
}

int fus_arr_pop_l(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    fus_arr_get(a, 0, value_ptr);
    if(fus_arr_resize_values_start(a, a->values_start+1))return 1;
    return 0;
}

int fus_arr_push_r(struct fus_arr_t *a, struct fus_value_t value){
    if(fus_arr_resize_values_end(a, a->values_end+1))return 1;
    fus_arr_set(a, a->values_end - a->values_start - 1, value);
    return 0;
}

int fus_arr_pop_r(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    fus_arr_get(a, a->values_end - a->values_start - 1, value_ptr);
    if(fus_arr_resize_values_end(a, a->values_end-1))return 1;
    return 0;
}

