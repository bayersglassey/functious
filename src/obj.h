#ifndef _FUS_OBJ_H_
#define _FUS_OBJ_H_


struct fus_obj_type_t {
    int refcount;
    int n_ys;
    int *ys;
};

struct fus_obj_t {
    int refcount;
    struct fus_obj_type_t *type;
    int n_values;
    struct fus_value_t *values;
};


#endif