#ifndef _FUS_OBJ_H_
#define _FUS_OBJ_H_

#include "T.h"


struct fus_obj_type_t {
    int refcount;
    int n_sym_is;
    int *sym_is;
};

struct fus_obj_t {
    int refcount;
    struct fus_obj_type_t *type;
    int n_values;
    struct fus_value_t *values;
};



DECLARE_FUS_ATTACH(obj_type)
DECLARE_FUS_DETACH(obj_type)


DECLARE_FUS_ATTACH(obj)
DECLARE_FUS_DETACH(obj)


void fus_obj_type_init(struct fus_obj_type_t *type);
void fus_obj_type_cleanup(struct fus_obj_type_t *type);

void fus_obj_init(struct fus_obj_t *o);
void fus_obj_cleanup(struct fus_obj_t *o);


#endif