
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "str.h"
#include "arr.h"
#include "obj.h"
#include "fun.h"


/* Types & Signatures */

int index_of(const char *s, char c){
    char *s2 = strchr(s, c);
    if(s2 == NULL)return -1;
    return s2 - s;
}

enum fus_type_e fus_type_from_c(char c){
    return index_of(FUS_TYPE_SIGNATURE, c);
}

int fus_type_to_c(enum fus_type_e type){
    if(type < 0 || type >= FUS_TYPES)return '!';
    return FUS_TYPE_SIGNATURE[type];
}




/* General methods */

struct fus_value_t fus_value_tagged(int y, struct fus_value_t value){
    value.tag = y;
    return value;
}


/* creation: */

struct fus_value_t fus_value_str(struct fus_str_t *s){
    struct fus_value_t value;
    value.type = FUS_TYPE_STR;
    value.tag = FUS_TAG_NONE;
    value.u.s = s;
    return value;
}

struct fus_value_t fus_value_fun(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_FUN;
    value.tag = FUS_TAG_NONE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_arr(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ARR;
    value.tag = FUS_TAG_NONE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_err(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ERR;
    value.tag = FUS_TAG_NONE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_obj(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_OBJ;
    value.tag = FUS_TAG_NONE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_code(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_CODE;
    value.tag = FUS_TAG_NONE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_bool(bool b){
    struct fus_value_t value;
    value.type = FUS_TYPE_BOOL;
    value.tag = FUS_TAG_NONE;
    value.u.b = b;
    return value;
}

struct fus_value_t fus_value_int(int i){
    struct fus_value_t value;
    value.type = FUS_TYPE_INT;
    value.tag = FUS_TAG_NONE;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_action(enum fus_action_e i){
    struct fus_value_t value;
    value.type = FUS_TYPE_ACTION;
    value.tag = FUS_TAG_NONE;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_sym(int y){
    struct fus_value_t value;
    value.type = FUS_TYPE_SYM;
    value.tag = FUS_TAG_NONE;
    value.u.y = y;
    return value;
}

struct fus_value_t fus_value_void(){
    struct fus_value_t value;
    value.type = FUS_TYPE_VOID;
    value.tag = FUS_TAG_NONE;
    value.u.i = 0;
    return value;
}



/* fus_value_t */

struct fus_value_t fus_value(enum fus_type_e type){
    switch(type){
        case FUS_TYPE_STR: return fus_value_str(NULL);
        case FUS_TYPE_FUN: return fus_value_fun(NULL);
        case FUS_TYPE_OBJ: return fus_value_obj(NULL);
        case FUS_TYPE_ARR: return fus_value_arr(NULL);
        case FUS_TYPE_ERR: return fus_value_err(NULL);
        case FUS_TYPE_CODE: return fus_value_code(NULL);
        case FUS_TYPE_BOOL: return fus_value_bool(false);
        case FUS_TYPE_INT: return fus_value_int(0);
        case FUS_TYPE_ACTION: return fus_value_int(FUS_ACTION_NONE);
        case FUS_TYPE_SYM: return fus_value_sym(0);

        default:
        case FUS_TYPE_VOID: return fus_value_void();
    }
}

struct fus_value_header_t *fus_value_get_header(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_STR:
            return value.u.s != NULL? &value.u.s->header: NULL;
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            return value.u.a != NULL? &value.u.a->header: NULL;
        default:
            return NULL;
    }
}

void fus_value_attach(struct fus_value_t value, int refcount){
    switch(value.type){
        case FUS_TYPE_STR:
            fus_str_attach(value.u.s, refcount); break;
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            fus_arr_attach(value.u.a, refcount); break;
        default:
            break;
    }
}

bool fus_value_detach(struct fus_value_t value, int refcount, bool free_if_no_refs){
    switch(value.type){
        case FUS_TYPE_STR:
            return fus_str_detach(value.u.s, refcount, free_if_no_refs);
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            return fus_arr_detach(value.u.a, refcount, free_if_no_refs);
        default:
            break;
    }
    return false;
}


void fus_repr_tabs(FILE *f, int indent, int depth){
    int spaces = indent * depth;
    for(int i = 0; i < spaces; i++)fprintf(f, " ");
}

void fus_repr_break(FILE *f, int indent, int depth){
    if(indent)fprintf(f, "\n");
}

void fus_repr_separator(FILE *f, int indent, int depth){
    if(indent)fprintf(f, "\n");
    else fprintf(f, " ");
}

void fus_value_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_value_t value, int indent, int depth, bool is_fusb){
    fus_repr_tabs(f, indent, depth);
    if(!is_fusb && value.tag != FUS_TAG_NONE){
        const char *name = fus_nametable_get_name(nametable, value.tag);
        fprintf(f, "%s: ", name);
    }
    switch(value.type){
        case FUS_TYPE_STR:
            fus_str_repr(f, action_infos, nametable, value.u.s, indent, depth, is_fusb); break;
        case FUS_TYPE_FUN:
            fus_fun_repr(f, action_infos, nametable, value.u.a, indent, depth, is_fusb); break;
        case FUS_TYPE_ARR:
            fus_arr_repr(f, action_infos, nametable, value.u.a, indent, depth, is_fusb); break;
        case FUS_TYPE_ERR: fprintf(f, "%%err"); break;
        case FUS_TYPE_OBJ:
            fus_obj_repr(f, action_infos, nametable, value.u.a, indent, depth, is_fusb); break;
        case FUS_TYPE_CODE:
            fus_arr_repr(f, action_infos, nametable, value.u.a, indent, depth, is_fusb); break;
        case FUS_TYPE_VOID: fprintf(f, "%s", "%void"); break;
        case FUS_TYPE_BOOL: fprintf(f, "%s", value.u.b? "%true": "%false"); break;
        case FUS_TYPE_INT: fprintf(f, "%i", value.u.i); break;
        case FUS_TYPE_ACTION: fprintf(f, "<ACTION %i>", value.u.i); break;
        case FUS_TYPE_SYM: fprintf(f, "`%s", fus_nametable_get_name(nametable, value.u.y)); break;
        default: fprintf(f, "<UNKNOWN: %i>", value.type); break;
    }
    if(is_fusb && value.tag != FUS_TAG_NONE){
        const char *name = fus_nametable_get_name(nametable, value.tag);
        fprintf(f, " :%s", name);
    }
}

