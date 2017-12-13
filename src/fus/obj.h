#ifndef _FUS_OBJ_H_
#define _FUS_OBJ_H_

#include "arr.h"
#include "value.h"

struct fus_arr_t;
struct fus_value_t;
int fus_obj_get_int(struct fus_arr_t *a, int i, int *y_ptr, struct fus_value_t *value_ptr);
int fus_obj_get_sym(struct fus_arr_t *a, int *i_ptr, int y, struct fus_value_t *value_ptr);
int fus_obj_set_int(struct fus_arr_t *a, int i, int *y, struct fus_value_t value);
int fus_obj_set_sym(struct fus_arr_t *a, int *i, int y, struct fus_value_t value);

void fus_obj_repr_inner(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
);
void fus_obj_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable,
    struct fus_arr_t *a, int indent, int depth, bool is_fusb
);

#endif