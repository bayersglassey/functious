#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_


struct fus_arr_t {
    int refcount;
    int values_size;
    int n_values;
    struct fus_value_t *values;
};


#endif