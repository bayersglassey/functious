#ifndef _FUS_OBJ_H_
#define _FUS_OBJ_H_

#include "arr.h"
#include "value.h"

struct fus_arr_t;
struct fus_value_t;
struct fus_arr_t *fus_obj_create();
int fus_obj_get_int(struct fus_arr_t *a, int i, int *y_ptr, struct fus_value_t *value_ptr);
int fus_obj_get_sym(struct fus_arr_t *a, int *i_ptr, int y, struct fus_value_t *value_ptr);
int fus_obj_set_int(struct fus_arr_t *a, int i, int *y, struct fus_value_t value);
int fus_obj_set_sym(struct fus_arr_t *a, int *i, int y, struct fus_value_t value);

#endif