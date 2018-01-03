
#include <stdio.h>
#include <stdlib.h>

#include "util/util.h"
#include "nametable.h"
#include "builtin.h"
#include "arr.h"
#include "obj.h"

struct fus_arr_t *fus_obj_create(){
    struct fus_arr_t *a = fus_arr_create(0);
    if(a == NULL)return NULL;
    a->label = FUS_BUILTIN_OBJ;
    return a;
}

int fus_obj_get_int(struct fus_arr_t *a, int i, int *y_ptr, struct fus_value_t *value_ptr){
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start)){
        ERR_INFO(); fprintf(stderr, "Could not get from obj\n");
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
    // ERR_INFO(); fprintf(stderr, "Could not get from obj\n");
    return 2;
}


int fus_obj_set_int(struct fus_arr_t *a, int i, int *y, struct fus_value_t value){
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start)){
        ERR_INFO(); fprintf(stderr, "Could not set to obj\n");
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
        ERR_INFO(); fprintf(stderr, "Could not set to obj\n");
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

