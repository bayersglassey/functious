
#include <stdbool.h>
#include <stdio.h>

#include "value.h"


#define DEFINE_FUS_VALUE_T(FUS_T, fus_t, t_uu, uu) \
    struct fus_value_t fus_value_##fus_t(t_uu uu){ \
        struct fus_value_t value; \
        value.type = FUS_TYPE_##FUS_T; \
        value.u.uu = uu; \
        return value; \
    } \

DEFINE_FUS_VALUE_T(VOID, void, int, v)
DEFINE_FUS_VALUE_T(BOOL, bool, bool, b)
DEFINE_FUS_VALUE_T(INT, int, int, i)
DEFINE_FUS_VALUE_T(SYM, sym, int, y)
DEFINE_FUS_VALUE_T(BIGINT, bigint, struct fus_bigint_t *, bi)
DEFINE_FUS_VALUE_T(STR, str, struct fus_str_t *, s)
DEFINE_FUS_VALUE_T(ARR, arr, struct fus_arr_t *, a)
DEFINE_FUS_VALUE_T(ERR, err, struct fus_err_t *, e)
DEFINE_FUS_VALUE_T(OBJ, obj, struct fus_obj_t *, o)
DEFINE_FUS_VALUE_T(FUN, fun, struct fus_fun_t *, f)



void fus_value_attach(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_BIGINT: fus_bigint_attach(value.u.bi); break;
        case FUS_TYPE_STR: fus_str_attach(value.u.s); break;
        case FUS_TYPE_FUN: fus_fun_attach(value.u.f); break;
        case FUS_TYPE_ARR: fus_arr_attach(value.u.a); break;
        case FUS_TYPE_ERR: fus_err_attach(value.u.e); break;
        case FUS_TYPE_OBJ: fus_obj_attach(value.u.o); break;
        case FUS_TYPE_VOID:
        case FUS_TYPE_BOOL:
        case FUS_TYPE_INT:
        case FUS_TYPE_SYM:
        default: break;
    }
}

bool fus_value_detach(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_BIGINT: return fus_bigint_detach(value.u.bi);
        case FUS_TYPE_STR: return fus_str_detach(value.u.s);
        case FUS_TYPE_FUN: return fus_fun_detach(value.u.f);
        case FUS_TYPE_ARR: return fus_arr_detach(value.u.a);
        case FUS_TYPE_ERR: return fus_err_detach(value.u.e);
        case FUS_TYPE_OBJ: return fus_obj_detach(value.u.o);
        case FUS_TYPE_VOID:
        case FUS_TYPE_BOOL:
        case FUS_TYPE_INT:
        case FUS_TYPE_SYM:
        default: break;
    }
    return false;
}


bool fus_value_is_valid(struct fus_value_t value){
    return value.type > FUS_TYPE_VOID && value.type < FUS_TYPES;
}

