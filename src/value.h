#ifndef _FUS_VALUE_H_
#define _FUS_VALUE_H_

#include "bigint.h"
#include "str.h"
#include "fun.h"
#include "arr.h"
#include "err.h"
#include "obj.h"


enum fus_type_e {
    /* Needs to start with FUS_TYPE_VOID and end with FUS_TYPES in order for fus_value_is_valid() to work correctly */
    FUS_TYPE_VOID,
    FUS_TYPE_BOOL, FUS_TYPE_INT, FUS_TYPE_BIGINT, FUS_TYPE_SYM,
    FUS_TYPE_STR, FUS_TYPE_FUN, FUS_TYPE_ARR, FUS_TYPE_ERR, FUS_TYPE_OBJ,
    FUS_TYPES
};

struct fus_value_t {
    enum fus_type_e type;
    union {
        int v;
        bool b;
        int i;
        struct fus_bigint_t *bi;
        int y;
        struct fus_str_t *s;
        struct fus_fun_t *f;
        struct fus_arr_t *a;
        struct fus_err_t *e;
        struct fus_obj_t *o;
    } u;
};




void fus_value_attach(struct fus_value_t value);
bool fus_value_detach(struct fus_value_t value);



struct fus_value_t fus_value_void(int v);
struct fus_value_t fus_value_bool(bool b);
struct fus_value_t fus_value_int(int i);
struct fus_value_t fus_value_sym(int sym_i);
struct fus_value_t fus_value_bigint(struct fus_bigint_t *bi);
struct fus_value_t fus_value_str(struct fus_str_t *s);
struct fus_value_t fus_value_arr(struct fus_arr_t *a);
struct fus_value_t fus_value_err(struct fus_err_t *e);
struct fus_value_t fus_value_obj(struct fus_obj_t *o);


bool fus_value_is_valid(struct fus_value_t value);


#endif