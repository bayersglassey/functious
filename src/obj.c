
#include <stdlib.h>

#include "obj.h"


int fus_obj_get_int(struct fus_arr_t *a, int i, int *y, struct fus_value_t *value){
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start))return 2;
    int j = i * 2 + a->values_start;
    if(y != NULL)*y = a->values[j].u.y;
    if(value != NULL)*value = a->values[j + 1];
    return 0;
}

int fus_obj_get_sym(struct fus_arr_t *a, int *i, int y, struct fus_value_t *value){
    if(a == NULL)return 2;
    for(int j = a->values_start; j < a->values_end; j += 2){
        if(a->values[j].u.y == y){
            if(i != NULL)*i = (j - a->values_start) / 2;
            if(value != NULL)*value = a->values[j + 1];
            return 0;
        }
    }
    return 2;
}


int fus_obj_set_int(struct fus_arr_t **a_ptr, int i, int *y, struct fus_value_t value){
    struct fus_arr_t *a = *a_ptr;
    if(a == NULL || i < 0 || i >= (a->values_end - a->values_start))return 2;
    int j = i * 2 + a->values_start;
    if(y != NULL)*y = a->values[j].u.y;
    a->values[j + 1] = value;
    fus_value_attach(value, 1);
    return 0;
}

int fus_obj_set_sym(struct fus_arr_t **a_ptr, int *i, int y, struct fus_value_t value){

    /* allocate arr if necessary */
    struct fus_arr_t *a = *a_ptr;
    if(a == NULL){
        a = malloc(sizeof(*a));
        if(a == NULL)return 1;
        fus_arr_init(a);
        *a_ptr = a;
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
        while(new_values_end > new_values_size)new_values_size *= 2;
        struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
        if(new_values == NULL)return 1;
        a->values = new_values;
        a->values_size = new_values_size;
    }
    if(i != NULL)*i = a->values_end - a->values_start - 1;
    a->values_end = new_values_end;
    a->values[new_values_end - 1] = value;
    fus_value_attach(value, 1);
    return 0;

}

