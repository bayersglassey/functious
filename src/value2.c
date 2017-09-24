
#include <stdbool.h>
#include <stdio.h>

#include "value2.h"


struct fus_value_t fus_value_void(){
    struct fus_value_t value;
    value.type = FUS_TYPE_VOID;
    value.u.v = 0;
    return value;
}

struct fus_value_t fus_value_bool(bool b){
    struct fus_value_t value;
    value.type = FUS_TYPE_BOOL;
    value.u.b = b;
    return value;
}

struct fus_value_t fus_value_int(int i){
    struct fus_value_t value;
    value.type = FUS_TYPE_INT;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_sym(int sym_i){
    struct fus_value_t value;
    value.type = FUS_TYPE_SYM;
    value.u.y = sym_i;
    return value;
}

struct fus_value_t fus_value_bigint(){
    struct fus_value_t value;
    value.type = FUS_TYPE_BIGINT;
    value.u.bi = NULL;
    return value;
}

struct fus_value_t fus_value_str(){
    struct fus_value_t value;
    value.type = FUS_TYPE_STR;
    value.u.s = NULL;
    return value;
}

struct fus_value_t fus_value_arr(){
    struct fus_value_t value;
    value.type = FUS_TYPE_ARR;
    value.u.a = NULL;
    return value;
}

struct fus_value_t fus_value_err(){
    struct fus_value_t value;
    value.type = FUS_TYPE_ERR;
    value.u.e = NULL;
    return value;
}

struct fus_value_t fus_value_obj(){
    struct fus_value_t value;
    value.type = FUS_TYPE_OBJ;
    value.u.o = NULL;
    return value;
}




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

