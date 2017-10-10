#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_


struct fus_arr_t {
    int refcount;
    int values_size;
    int values_start;
    int values_end;
    struct fus_value_t *values;
};

void fus_arr_debug_repr(FILE *f, struct fus_arr_t *a, int indent, int depth, bool is_fusb);

void fus_arr_len(struct fus_arr_t *a, int *len_ptr);
void fus_arr_get(struct fus_arr_t *a, int i, struct fus_value_t *value_ptr);
void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value);
int fus_arr_push_l(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_pop_l(struct fus_arr_t *a, struct fus_value_t *value_ptr);
int fus_arr_push_r(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_pop_r(struct fus_arr_t *a, struct fus_value_t *value_ptr);

#endif