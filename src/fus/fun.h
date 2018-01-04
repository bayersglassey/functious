#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include <stdbool.h>

#include "value.h"
#include "arr.h"

extern const char *fus_fun_scan_format;

struct fus_arr_t *fus_fun_create(struct fus_arr_t *code);

bool fus_value_is_fun(struct fus_value_t value);
bool fus_fun_validate(struct fus_arr_t *f);
bool fus_fun_is_continuation(struct fus_arr_t *f);

#endif