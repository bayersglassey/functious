#ifndef _FUS_VALUE_H_
#define _FUS_VALUE_H_

#include <stdio.h>
#include <stdbool.h>

#include "bigint.h"
#include "str.h"
#include "fun.h"
#include "arr.h"
#include "err.h"
#include "obj.h"



/*******************
 * STRUCTS & ENUMS *
 *******************/

enum fus_type_e {
    /* Needs to start with FUS_TYPE_VOID and end with FUS_TYPES in order for fus_value_is_valid() to work correctly */
    FUS_TYPE_VOID,
    FUS_TYPE_BOOL, FUS_TYPE_INT, FUS_TYPE_BIGINT, FUS_TYPE_SYM,
    FUS_TYPE_STR, FUS_TYPE_FUN, FUS_TYPE_ARR, FUS_TYPE_ERR, FUS_TYPE_OBJ,
    FUS_TYPES,
};

/* maps chars to FUS_TYPE_ ints */
#define FUS_TYPE_SIGNATURE "vbiIysfaeo"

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



/**********************
 * TYPES & SIGNATURES *
 **********************/

enum fus_type_e fus_type_from_c(char c);
int fus_type_to_c(enum fus_type_e type);


/***********************
 * METHOD DECLARATIONS *
 ***********************/

#define DECLARE_FUS_MEM_METHODS(fus_t, uu) \
    void fus_##fus_t##_init(struct fus_##fus_t##_t *uu); \
    void fus_##fus_t##_cleanup(struct fus_##fus_t##_t *uu); \
    void fus_##fus_t##_attach(struct fus_##fus_t##_t *uu, int refcount); \
    bool fus_##fus_t##_detach(struct fus_##fus_t##_t *uu, int refcount); \
    int fus_##fus_t##_alloc(struct fus_##fus_t##_t **uu##_ptr); \

#define DECLARE_FUS_REPR(fus_t, uu) \
    void fus_##fus_t##_repr(FILE *f, struct fus_##fus_t##_t *uu, int indent, int depth, bool is_fusb); \

#define DECLARE_FUS_VALUE_METHODS(fus_t, t_uu, uu) \
    struct fus_value_t fus_value_##fus_t(t_uu uu); \
    struct fus_value_t fus_value_##fus_t##_default(); \

#define DECLARE_FUS_RESIZE(fus_t, uu, t_array, array, size, zero) \
    int fus_##fus_t##_resize_##array(struct fus_##fus_t##_t *uu, int new_##size); \

DECLARE_FUS_VALUE_METHODS(void, int, v)
DECLARE_FUS_VALUE_METHODS(bool, bool, b)
DECLARE_FUS_VALUE_METHODS(int, int, i)
DECLARE_FUS_VALUE_METHODS(sym, int, y)
DECLARE_FUS_VALUE_METHODS(bigint, struct fus_bigint_t *, bi)
DECLARE_FUS_VALUE_METHODS(str, struct fus_str_t *, s)
DECLARE_FUS_VALUE_METHODS(arr, struct fus_arr_t *, a)
DECLARE_FUS_VALUE_METHODS(err, struct fus_err_t *, e)
DECLARE_FUS_VALUE_METHODS(obj, struct fus_obj_t *, o)
DECLARE_FUS_VALUE_METHODS(fun, struct fus_fun_t *, f)

DECLARE_FUS_MEM_METHODS(bigint, bi)
DECLARE_FUS_MEM_METHODS(str, s)
DECLARE_FUS_MEM_METHODS(arr, a)
DECLARE_FUS_MEM_METHODS(err, e)
DECLARE_FUS_MEM_METHODS(obj, o)
DECLARE_FUS_MEM_METHODS(fun, f)
DECLARE_FUS_MEM_METHODS(obj_type, type)
DECLARE_FUS_MEM_METHODS(code, code)

DECLARE_FUS_REPR(arr, a)

DECLARE_FUS_RESIZE(bigint, bi, int, i, i_len, 0)
DECLARE_FUS_RESIZE(str, s, char, s, size, '\0')
DECLARE_FUS_RESIZE(arr, a, struct fus_value_t, values, values_size, fus_value_void(0))
DECLARE_FUS_RESIZE(obj_type, type, int, upvals, n_ys, -1)
DECLARE_FUS_RESIZE(obj, o, struct fus_value_t, values, n_values, fus_value_void(0))
DECLARE_FUS_RESIZE(fun, f, struct fus_value_t, upvals, n_upvals, fus_value_void(0))
DECLARE_FUS_RESIZE(code, code, struct fus_value_t, values, n_values, fus_value_void(0))
DECLARE_FUS_RESIZE(code, code, struct fus_code_t *, codes, n_codes, NULL)
DECLARE_FUS_RESIZE(code, code, union fus_codepoint_u, codepoints, codepoints_size, fus_codepoint_none())


void fus_repr_tabs(FILE *f, int indent, int depth);
void fus_repr_break(FILE *f, int indent, int depth);
void fus_repr_separator(FILE *f, int indent, int depth);


/* value */
struct fus_value_t fus_value(enum fus_type_e type);
void fus_value_attach(struct fus_value_t value, int refcount);
bool fus_value_detach(struct fus_value_t value, int refcount);
void fus_value_repr(FILE *f, struct fus_value_t value, int indent, int depth, bool is_fusb);

bool fus_value_is_valid(struct fus_value_t value);


#endif