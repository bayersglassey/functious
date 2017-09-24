#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_

#include "T.h"


struct fus_arr_t {
    int refcount;
    int values_size;
    int n_values;
    struct fus_value_t *values;
};


DECLARE_FUS_ATTACH(arr)
DECLARE_FUS_DETACH(arr)

void fus_arr_init(struct fus_arr_t *a);
void fus_arr_cleanup(struct fus_arr_t *a);

#endif