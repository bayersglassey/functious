
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "arr.h"
#include "value.h"
#include "value_header.h"
#include "util/util.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_arr_init(struct fus_arr_t *a){
    fus_value_header_init(&a->header);
    a->values_size = 0;
    a->values_start = 0;
    a->values_end = 0;
    a->values = NULL;

    a->walk_parent = fus_value_void();
    a->walk_child_i = 0;
}

void fus_arr_cleanup(struct fus_arr_t *a){
    if(a == NULL)return;
    for(int i = a->values_start; i < a->values_end; i++){
        fus_value_detach(a->values[i], 1, true);
    }
    free(a->values);
    fus_arr_init(a);
}


void fus_arr_attach(struct fus_arr_t *a, int refcount){
    if(a == NULL)return;
    a->header.refcount += refcount;
}

bool fus_arr_detach(struct fus_arr_t *a, int refcount, bool free_if_no_refs){
    if(a == NULL)return false;
    a->header.refcount -= refcount;
    if(a->header.refcount < 0){
        fprintf(stderr, "WARNING: Negative arr refcount: %i - %i = %i\n",
            a->header.refcount + refcount, refcount, a->header.refcount);
    }
    if(free_if_no_refs && a->header.refcount <= 0){
        fus_arr_cleanup(a);
        free(a);
        return true;
    }
    return false;
}

int fus_arr_mkunique(struct fus_arr_t **a_ptr){
    struct fus_arr_t *a = *a_ptr;
    if(a == NULL){
        a = malloc(sizeof(*a));
        if(a == NULL)return 1;
        fus_arr_init(a);
        fus_arr_attach(a, 1);
        *a_ptr = a;
    }else if(a->header.refcount > 1){
        struct fus_arr_t *new_a = malloc(sizeof(*a));
        if(new_a == NULL)return 1;
        memcpy(new_a, a, sizeof(*a));

        /* new_a is "splitting off" one of the references to a, so that it can be modified without affecting the other references */
        a->header.refcount -= 1;
        new_a->header.refcount = 1;

        struct fus_value_t *new_values = malloc(sizeof(*new_a->values) * new_a->values_size);
        if(new_values == NULL)return 1;
        memcpy(new_values, new_a->values, sizeof(*new_values) * new_a->values_size);

        for(int i = new_a->values_start; i < new_a->values_end; i++){
            fus_value_attach(new_a->values[i], 1);
        }

        new_a->values = new_values;
        *a_ptr = new_a;
    }
    return 0;
}

struct fus_arr_t *fus_arr_create(int n){
    struct fus_arr_t *a = malloc(sizeof(*a));
    if(a == NULL)return NULL;
    fus_arr_init(a);
    if(fus_arr_push_r_many(a, fus_value_void(), n)){
        free(a);
        return NULL;
    }
    return a;
}


void fus_arr_repr_inner(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
){
    if(a != NULL){
        fprintf(f, "#%i ", a->header.refcount);
        for(int i = a->values_start; i < a->values_end; i++){
            if(i == a->values_start)fus_repr_break(f, indent, depth);
            else fus_repr_separator(f, indent, depth);
            fus_value_repr(f, action_infos, nametable, a->values[i], indent, depth, is_fusb);
        }
        if(a->values_end - a->values_start > 0)fus_repr_break(f, indent, depth);
    }
}
void fus_arr_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
){
    fprintf(f, is_fusb? "'(": "'(");

    fus_arr_repr_inner(f, action_infos, nametable, a, indent, depth+1, is_fusb);

    fus_repr_tabs(f, indent, depth);
    fprintf(f, is_fusb? ")": ")");
}

void fus_arr_repr_signature(FILE *f, struct fus_arr_t *a){
    printf("'(");
    for(int i = a->values_start; i < a->values_end; i++){
        printf("%c", fus_type_to_c(a->values[i].type));
    }
    printf(")");
}




/*
 * INTERNAL UTILITY FUNCTIONS:
 */

int fus_arr_resize_values(struct fus_arr_t *a, int new_values_size){
    /* NOTE: Does not affect refcounts! (Doesn't call attach/detach.) */
    int diff = new_values_size - a->values_size;

    if(new_values_size == 0){
        free(a->values);
        a->values = NULL;
    }else{
        struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
        if(new_values == NULL)return 1;

        if(diff > 0){
            for(int j = a->values_size; j < new_values_size; j++){
                new_values[j] = fus_value_void();
            }
        }
        a->values = new_values;
    }

    a->values_size = new_values_size;
    return 0;
}

int fus_arr_resize_values_start(struct fus_arr_t *a, int new_values_start, bool detach_on_shrink){
    int diff = new_values_start - a->values_start;

    if(detach_on_shrink && diff > 0){
        for(int i = a->values_start; i < new_values_start; i++){
            fus_value_detach(a->values[i], 1, true);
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

int fus_arr_resize_values_end(struct fus_arr_t *a, int new_values_end, bool detach_on_shrink){
    int diff = new_values_end - a->values_end;

    if(detach_on_shrink && diff < 0){
        for(int i = new_values_end; i < a->values_end; i++){
            fus_value_detach(a->values[i], 1, true);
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





int fus_arr_len(struct fus_arr_t *a){
    return a == NULL? 0: (a->values_end - a->values_start);
}

struct fus_value_t fus_arr_get(struct fus_arr_t *a, int i){
    // fus_value_attach(a->values[a->values_start + i], 1);
    return a->values[a->values_start + i];
}
struct fus_value_t fus_arr_get_first(struct fus_arr_t *a){
    return fus_arr_get(a, a->values_start);
}
struct fus_value_t fus_arr_get_last(struct fus_arr_t *a){
    return fus_arr_get(a, a->values_end - 1);
}

struct fus_value_t *fus_arr_get_ptr(struct fus_arr_t *a, int i){
    return &a->values[a->values_start + i];
}

void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value){
    fus_value_attach(value, 1);
    fus_value_detach(a->values[a->values_start + i], 1, true);
    a->values[a->values_start + i] = value;
}


int fus_arr_push_l(struct fus_arr_t *a, struct fus_value_t value){
    RET_IF_NZ(fus_arr_resize_values_start(a, a->values_start-1, true));
    fus_arr_set(a, 0, value);
    return 0;
}

int fus_arr_pop_l(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    if(value_ptr != NULL)*value_ptr = fus_arr_get(a, 0);
    RET_IF_NZ(fus_arr_resize_values_start(a, a->values_start+1, true));
    return 0;
}

int fus_arr_pop_l_many(struct fus_arr_t *a, struct fus_value_t *values_ptr, int n){
    if(values_ptr != NULL){
        for(int i = 0; i < n; i++){
            values_ptr[i] = fus_arr_get(a, i);
        }
    }
    RET_IF_NZ(fus_arr_resize_values_start(a, a->values_start+n, true));
    return 0;
}

int fus_arr_push_r(struct fus_arr_t *a, struct fus_value_t value){
    RET_IF_NZ(fus_arr_resize_values_end(a, a->values_end+1, true));
    fus_arr_set(a, a->values_end - a->values_start - 1, value);
    return 0;
}

int fus_arr_push_r_many(struct fus_arr_t *a, struct fus_value_t value, int n){
    int old_values_end = a->values_end;
    RET_IF_NZ(fus_arr_resize_values_end(a, a->values_end+n, true));
    fus_value_attach(value, n);
    for(int i = 0; i < n; i++){
        a->values[old_values_end + i] = value;
    }
    return 0;
}

int fus_arr_pop_r(struct fus_arr_t *a, struct fus_value_t *value_ptr){
    if(value_ptr != NULL)*value_ptr = fus_arr_get(a, a->values_end - a->values_start - 1);
    if(fus_arr_resize_values_end(a, a->values_end-1, true))return 1;
    return 0;
}

int fus_arr_resize(struct fus_arr_t *a, int new_len, bool detach_on_shrink){
    return fus_arr_resize_values_end(a, a->values_start + new_len, detach_on_shrink);
}


bool fus_arr_match_signature(struct fus_arr_t *a, int signature_len, const char *signature, bool strict){
    /*
        Expects an array signature, that is, a string whose characters
        represent the types according to FUS_TYPE_SIGNATURE.
    */
    int len = fus_arr_len(a);
    if(strict && signature_len > len)return false;
    for(int i = 0; i < signature_len; i++){
        char c = signature[signature_len - 1 - i];
        enum fus_type_e type = fus_type_from_c(c);
        struct fus_value_t value = fus_arr_get(a, len - 1 - i);
        if(c != '*' && type != value.type)return false;
    }
    return true;
}

void fus_arr_print_signature(FILE *file, struct fus_arr_t *a){
    int len = fus_arr_len(a);
    for(int i = 0; i < len; i++){
        struct fus_value_t value = fus_arr_get(a, i);
        fputc(fus_type_to_c(value.type), file);
    }
}
