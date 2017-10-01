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


DEFINE_FUS_ATTACH(arr)
DEFINE_FUS_DETACH(arr)


int fus_arr_resize(struct fus_arr_t *a, int new_values_size){
    int diff = new_values_size - a->values_size;

    struct fus_value_t *new_values = realloc(a->values, sizeof(*new_values) * new_values_size);
    if(new_values == NULL)return 1;

    if(diff > 0){
        for(int j = a->values_size; j < new_values_size; j++){
            new_values[j] = fus_value_void(0);
        }
    }

    a->values = new_values;
    a->values_size = new_values_size;

    return 0;
}

