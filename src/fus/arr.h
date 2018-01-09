#ifndef _FUS_ARR_H_
#define _FUS_ARR_H_

#include <stdio.h>
#include <stdbool.h>

#include "value.h"
#include "value_header.h"
#include "builtin.h"

struct fus_value_t;
struct fus_arr_t;

void fus_arr_init(struct fus_arr_t *a);
void fus_arr_cleanup(struct fus_arr_t *a);
void fus_arr_attach(struct fus_arr_t *a, int refcount);
bool fus_arr_detach(struct fus_arr_t *a, int refcount, bool free_if_no_refs);
int fus_arr_mkunique(struct fus_arr_t **a_ptr);
struct fus_arr_t *fus_arr_create(int n);
bool fus_value_is_arr(struct fus_value_t value, enum fus_builtin_e label);

int fus_arr_len(struct fus_arr_t *a);
struct fus_value_t fus_arr_get(struct fus_arr_t *a, int i);
struct fus_value_t fus_arr_get_first(struct fus_arr_t *a);
struct fus_value_t fus_arr_get_last(struct fus_arr_t *a);
struct fus_value_t *fus_arr_get_ptr(struct fus_arr_t *a, int i);
void fus_arr_set(struct fus_arr_t *a, int i, struct fus_value_t value);
int fus_arr_push_l(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_pop_l(struct fus_arr_t *a, struct fus_value_t *value_ptr);
int fus_arr_pop_l_many(struct fus_arr_t *a, struct fus_value_t *values_ptr, int n);
int fus_arr_push_r(struct fus_arr_t *a, struct fus_value_t value);
int fus_arr_push_r_many(struct fus_arr_t *a, struct fus_value_t value, int n);
int fus_arr_pop_r(struct fus_arr_t *a, struct fus_value_t *value_ptr);
int fus_arr_resize(struct fus_arr_t *a, int new_len, bool free_if_no_refs);

enum fus_builtin_e fus_arr_get_label(struct fus_arr_t *a);

bool fus_arr_match_signature(struct fus_arr_t *a, int signature_len, const char *signature, bool strict);
void fus_arr_print_signature(FILE *file, struct fus_arr_t *a);

#endif