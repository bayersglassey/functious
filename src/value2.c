
#include <stdbool.h>
#include <stdio.h>

#include "bigint.h"


/* bool */

struct fus_value_bool_t {
    bool b;
};


/* int */

struct fus_value_int_t {
    int i;
};


/* bigint */

struct fus_value_bigint_t {
    struct fus_bigint_t *bi;
};


/* sym */

struct fus_value_sym_t {
    struct name_entry_t *name;
};


/* str */

struct fus_str_t {
    int refcount;
    int size;
    int len;
    char s[];
};

struct fus_value_str_t {
    struct fus_str_t *s;
};


/* fun */

enum fus_action_e {
    FUS_ACTION_DUP, FUS_ACTION_DROP, FUS_ACTION_SWAP,
    FUS_ACTION_LITERAL,
    FUS_ACTIONS
};

struct fus_action_t {
    enum fus_action_e action_code;
};

struct fus_code_t {
    int refcount;
    int n_names;
    struct name_entry_t *names;
    int actions_size;
    int n_actions;
    struct fus_action_t actions[];
};

struct fus_fun_t {
    int refcount;
    struct fus_code_t *code;
    int n_vars;
    int n_upvals;
    struct fus_value_t upvals[];
};

struct fus_value_fun_t {
    struct fus_fun_t *f;
};


/* arr */

struct fus_arr_t {
    int refcount;
    int values_size;
    int n_values;
    struct fus_value_t values[];
};

struct fus_value_arr_t {
    struct fus_arr_t *a;
};


/* obj */

struct fus_obj_type_t {
    int refcount;
    int n_names;
    struct name_entry_t names[];
};

struct fus_obj_t {
    int refcount;
    struct fus_obj_type_t *type;
    struct fus_value_t values[];
};

struct fus_value_obj_t {
    struct fus_obj_t *o;
};


/* err */

struct fus_err_t {
    int refcount;
    const char *msg;
};

struct fus_value_err_t {
    struct fus_err_t *e;
};


/* value */

enum fus_type_e {
    FUS_TYPE_BOOL, FUS_TYPE_INT, FUS_TYPE_BIGINT, FUS_TYPE_SYM,
    FUS_TYPE_STR, FUS_TYPE_FUN, FUS_TYPE_ARR, FUS_TYPE_ERR, FUS_TYPE_OBJ,
    FUS_TYPES
};

struct fus_value_t {
    enum fus_type_e type;
    union {
        struct fus_value_bool_t b;
        struct fus_value_int_t i;
        struct fus_value_bigint_t bi;
        struct fus_value_sym_t y;
        struct fus_value_str_t s;
        struct fus_value_fun_t f;
        struct fus_value_arr_t a;
        struct fus_value_err_t e;
        struct fus_value_obj_t o;
    } data;
};

