
#include <stdbool.h>

#include "util/util.h"
#include "value.h"
#include "builtin.h"
#include "fun.h"

#define FUS_FUN_LEN 6

const char *fus_fun_scan_format = "'(aiaaa*)";

struct fus_arr_t *fus_fun_create(struct fus_arr_t *code){
    struct fus_arr_t *f = fus_arr_create(FUS_FUN_LEN);
    if(f == NULL)return NULL;
    struct fus_arr_t *stack = fus_arr_create(0);
    if(stack == NULL)return NULL;
    struct fus_arr_t *vars = fus_obj_create(0);
    if(vars == NULL)return NULL;
    struct fus_arr_t *callstack = fus_arr_create(0);
    if(callstack == NULL)return NULL;

    f->label = FUS_BUILTIN_FUN;
    fus_arr_set(f, 0, fus_value_arr(code));
    fus_arr_set(f, 1, fus_value_int(0)); /* code_index */
    fus_arr_set(f, 2, fus_value_arr(stack));
    fus_arr_set(f, 3, fus_value_arr(vars));
    fus_arr_set(f, 4, fus_value_arr(callstack));
    fus_arr_set(f, 5, fus_value_void()); /* parent */
    return f;
}

bool fus_value_is_fun(struct fus_value_t value){
    return value.type == FUS_TYPE_ARR && fus_arr_get_label(value.u.a) == FUS_BUILTIN_FUN;
}

bool fus_fun_validate(struct fus_arr_t *f){
    if(
        fus_arr_get_label(f) == FUS_BUILTIN_FUN &&
        fus_arr_len(f) == FUS_FUN_LEN
    ){
        struct fus_arr_t *code;
        int code_index;
        struct fus_arr_t *stack;
        struct fus_arr_t *vars;
        struct fus_arr_t *callstack;
        struct fus_value_t parent;
        int e = fus_value_scan(fus_value_arr(f), "'(aiaaa*)", &code, &code_index, &stack, &vars, &callstack, &parent);
        if(
            e != 0 ||
            fus_arr_get_label(code) != FUS_BUILTIN_CODE ||
            fus_arr_get_label(stack) != FUS_BUILTIN_VOID ||
            fus_arr_get_label(vars) != FUS_BUILTIN_OBJ
        )return false;
        return fus_value_is_void(parent) || fus_value_is_fun(parent);
    }
    return false;
}

bool fus_fun_is_continuation(struct fus_arr_t *f){
    /* assumes f is a valid fun */
    struct fus_arr_t *code;
    int code_index;
    struct fus_arr_t *stack;
    struct fus_arr_t *vars;
    struct fus_arr_t *callstack;
    struct fus_value_t parent;

    int e = fus_value_scan(fus_value_arr(f), fus_fun_scan_format, &code, &code_index, &stack, &vars, &callstack, &parent);
    if(e != 0){
        ERR_INFO(); fprintf(stderr, "Invalid fun: failed to scan as %s\n", fus_fun_scan_format);

        /* can't actually return an error, though...
        Default is true so we'll see all elements of f in value_repr etc */
        return true;
    }

    return
        code_index != 0 ||
        fus_arr_len(stack) != 0 ||
        fus_arr_len(vars) != 0 ||
        fus_arr_len(callstack) != 0
    ;
}
