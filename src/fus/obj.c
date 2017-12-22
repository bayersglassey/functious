
#include <stdio.h>
#include <stdlib.h>

#include "util/util.h"
#include "nametable.h"
#include "arr.h"
#include "obj.h"


int fus_obj_get_int(struct fus_arr_t *a, int i, int *y_ptr, struct fus_value_t *value_ptr){
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start)){
        fprintf(stderr, "%s: %i: Could not get from obj\n", __func__, __LINE__);
        return 2;
    }
    int j = i * 2 + a->values_start;
    if(y_ptr != NULL)*y_ptr = a->values[j].u.y;
    if(value_ptr != NULL)*value_ptr = a->values[j + 1];
    return 0;
}

int fus_obj_get_sym(struct fus_arr_t *a, int *i_ptr, int y, struct fus_value_t *value_ptr){
    if(a != NULL){
        for(int j = a->values_start; j < a->values_end; j += 2){
            if(a->values[j].u.y == y){
                if(i_ptr != NULL)*i_ptr = (j - a->values_start) / 2;
                if(value_ptr != NULL)*value_ptr = a->values[j + 1];
                return 0;
            }
        }
    }
    // fprintf(stderr, "%s: %i: Could not get from obj\n", __func__, __LINE__);
    return 2;
}


int fus_obj_set_int(struct fus_arr_t *a, int i, int *y, struct fus_value_t value){
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start)){
        fprintf(stderr, "%s: %i: Could not set to obj\n", __func__, __LINE__);
        return 2;
    }
    int j = i * 2 + a->values_start;
    if(y != NULL)*y = a->values[j].u.y;
    a->values[j + 1] = value;
    fus_value_attach(value, 1);
    return 0;
}

int fus_obj_set_sym(struct fus_arr_t *a, int *i, int y, struct fus_value_t value){
    if(a == NULL){
        fprintf(stderr, "%s: %i: Could not set to obj\n", __func__, __LINE__);
        return 2;
    }

    /* search for existing entry and if found, update it */
    for(int j = a->values_start; j < a->values_end; j += 2){
        if(a->values[j].u.y == y){
            if(i != NULL)*i = (j - a->values_start) / 2;
            a->values[j + 1] = value;
            fus_value_attach(value, 1);
            return 0;
        }
    }

    /* if not found, create a new entry */
    int new_values_end = a->values_end + 2;
    if(new_values_end > a->values_size){
        int new_values_size = a->values_size * 2;
        if(new_values_size == 0)new_values_size = 1;
        while(new_values_end > new_values_size)new_values_size *= 2;
        struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
        if(new_values == NULL)return 1;
        a->values = new_values;
        a->values_size = new_values_size;
    }
    if(i != NULL)*i = a->values_end - a->values_start - 1;
    a->values_end = new_values_end;
    a->values[new_values_end - 2] = fus_value_sym(y);
    a->values[new_values_end - 1] = value;
    fus_value_attach(value, 1);
    return 0;

}


void fus_obj_repr_inner(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
){
    if(a != NULL){
        fprintf(f, "#%i ", a->header.refcount);
        for(int i = a->values_start; i < a->values_end; i+=2){
            if(i == a->values_start)fus_repr_break(f, indent, depth);
            else fus_repr_separator(f, indent, depth);
            fus_value_repr(f, action_infos, nametable, a->values[i+1], indent, depth, is_fusb);
            const char *name = fus_nametable_get_name(nametable, a->values[i].u.y);
            fprintf(f, " =.%s", name);
        }
        if(a->values_end - a->values_start > 0)fus_repr_break(f, indent, depth);
    }
}

void fus_obj_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
){
    fprintf(f, is_fusb? "($": "$(");

    fus_obj_repr_inner(f, action_infos, nametable, a, indent, depth+1, is_fusb);

    fus_repr_tabs(f, indent, depth);
    fprintf(f, is_fusb? ")": ")");
}
