
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "value.h"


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



/* Attach & Detach */

#define DEFINE_FUS_ATTACH_DETACH(fus_t, uu) \
    \
    void fus_##fus_t##_attach(struct fus_##fus_t##_t *uu, int refcount){ \
        if(uu == NULL)return; \
        uu->refcount += refcount; \
    } \
    \
    bool fus_##fus_t##_detach(struct fus_##fus_t##_t *uu, int refcount){ \
        if(uu == NULL)return false; \
        uu->refcount -= refcount; \
        if(uu->refcount < 0){ \
            fprintf(stderr, "WARNING: Negative " #fus_t " refcount: %i - %i = %i\n", \
                uu->refcount + refcount, refcount, uu->refcount); \
        } \
        if(uu->refcount <= 0){ \
            fus_##fus_t##_cleanup(uu); \
            free(uu); \
            return true; \
        } \
        return false; \
    } \
    int fus_##fus_t##_alloc(struct fus_##fus_t##_t **uu##_ptr){ \
        struct fus_##fus_t##_t *uu= *uu##_ptr; \
        if(uu == NULL){ \
            uu = malloc(sizeof(*uu)); \
            if(uu == NULL)return 1; \
            fus_##fus_t##_init(uu); \
            *uu##_ptr = uu; \
        } \
        return 0; \
    } \

DEFINE_FUS_ATTACH_DETACH(bigint, bi)
DEFINE_FUS_ATTACH_DETACH(str, s)
DEFINE_FUS_ATTACH_DETACH(arr, a)
DEFINE_FUS_ATTACH_DETACH(err, e)
DEFINE_FUS_ATTACH_DETACH(obj_type, type)
DEFINE_FUS_ATTACH_DETACH(obj, o)
DEFINE_FUS_ATTACH_DETACH(fun, f)
DEFINE_FUS_ATTACH_DETACH(code, code)


/* General methods */

#define DEFINE_FUS_VALUE_METHODS(FUS_T, fus_t, t_uu, uu, default_uu) \
    \
    /* creation: */ \
    struct fus_value_t fus_value_##fus_t(t_uu uu){ \
        struct fus_value_t value; \
        value.type = FUS_TYPE_##FUS_T; \
        value.u.uu = uu; \
        return value; \
    } \
    \
    struct fus_value_t fus_value_##fus_t##_default(){ \
        struct fus_value_t value; \
        value.type = FUS_TYPE_##FUS_T; \
        value.u.uu = default_uu; \
        return value; \
    } \

DEFINE_FUS_VALUE_METHODS(VOID, void, int, v, 0)
DEFINE_FUS_VALUE_METHODS(BOOL, bool, bool, b, false)
DEFINE_FUS_VALUE_METHODS(INT, int, int, i, 0)
DEFINE_FUS_VALUE_METHODS(SYM, sym, int, y, -1)
DEFINE_FUS_VALUE_METHODS(BIGINT, bigint, struct fus_bigint_t *, bi, NULL)
DEFINE_FUS_VALUE_METHODS(STR, str, struct fus_str_t *, s, NULL)
DEFINE_FUS_VALUE_METHODS(ARR, arr, struct fus_arr_t *, a, NULL)
DEFINE_FUS_VALUE_METHODS(ERR, err, struct fus_err_t *, e, NULL)
DEFINE_FUS_VALUE_METHODS(OBJ, obj, struct fus_obj_t *, o, NULL)
DEFINE_FUS_VALUE_METHODS(FUN, fun, struct fus_fun_t *, f, NULL)



/* Resizing */

#define DEFINE_FUS_RESIZE(fus_t, uu, t_array, array, size, zero) \
    int fus_##fus_t##_resize_##array(struct fus_##fus_t##_t *uu, int new_##size){ \
        int diff = new_##size - uu->size; \
        \
        if(new_##size == 0){ \
            free(uu->array);\
            uu->array = NULL; \
        }else{ \
            t_array *new_##array = realloc(uu->array, sizeof(*new_##array) * new_##size); \
            if(new_##array == NULL)return 1; \
            \
            if(diff > 0){ \
                for(int j = uu->size; j < new_##size; j++){ \
                    new_##array[j] = zero; \
                } \
            } \
            uu->array = new_##array; \
        } \
        \
        uu->size = new_##size; \
        return 0; \
    } \


DEFINE_FUS_RESIZE(bigint, bi, int, i, i_len, 0)
DEFINE_FUS_RESIZE(str, s, char, s, size, '\0')
DEFINE_FUS_RESIZE(arr, a, struct fus_value_t, values, values_size, fus_value_void(0))
DEFINE_FUS_RESIZE(obj_type, type, int, ys, n_ys, -1)
DEFINE_FUS_RESIZE(obj, o, struct fus_value_t, values, n_values, fus_value_void(0))
DEFINE_FUS_RESIZE(fun, f, struct fus_value_t, upvals, n_upvals, fus_value_void(0))
DEFINE_FUS_RESIZE(code, code, struct fus_value_t, values, n_values, fus_value_void(0))
DEFINE_FUS_RESIZE(code, code, struct fus_code_t *, codes, n_codes, NULL)
DEFINE_FUS_RESIZE(code, code, union fus_codepoint_u, codepoints, codepoints_size, fus_codepoint_none())




/* fus_value_t */

struct fus_value_t fus_value(enum fus_type_e type){
    switch(type){
        case FUS_TYPE_BIGINT: return fus_value_bigint_default();
        case FUS_TYPE_STR: return fus_value_str_default();
        case FUS_TYPE_FUN: return fus_value_fun_default();
        case FUS_TYPE_ARR: return fus_value_arr_default();
        case FUS_TYPE_ERR: return fus_value_err_default();
        case FUS_TYPE_BOOL: return fus_value_bool_default();
        case FUS_TYPE_INT: return fus_value_int_default();
        case FUS_TYPE_SYM: return fus_value_sym_default();

        default:
        case FUS_TYPE_VOID: return fus_value_void_default();
    }
}

void fus_value_attach(struct fus_value_t value, int refcount){
    switch(value.type){
        case FUS_TYPE_BIGINT: fus_bigint_attach(value.u.bi, refcount); break;
        case FUS_TYPE_STR: fus_str_attach(value.u.s, refcount); break;
        case FUS_TYPE_FUN: fus_fun_attach(value.u.f, refcount); break;
        case FUS_TYPE_ARR: fus_arr_attach(value.u.a, refcount); break;
        case FUS_TYPE_ERR: fus_err_attach(value.u.e, refcount); break;
        case FUS_TYPE_OBJ: fus_obj_attach(value.u.o, refcount); break;
        case FUS_TYPE_VOID:
        case FUS_TYPE_BOOL:
        case FUS_TYPE_INT:
        case FUS_TYPE_SYM:
        default: break;
    }
}

bool fus_value_detach(struct fus_value_t value, int refcount){
    switch(value.type){
        case FUS_TYPE_BIGINT: return fus_bigint_detach(value.u.bi, refcount);
        case FUS_TYPE_STR: return fus_str_detach(value.u.s, refcount);
        case FUS_TYPE_FUN: return fus_fun_detach(value.u.f, refcount);
        case FUS_TYPE_ARR: return fus_arr_detach(value.u.a, refcount);
        case FUS_TYPE_ERR: return fus_err_detach(value.u.e, refcount);
        case FUS_TYPE_OBJ: return fus_obj_detach(value.u.o, refcount);
        case FUS_TYPE_VOID:
        case FUS_TYPE_BOOL:
        case FUS_TYPE_INT:
        case FUS_TYPE_SYM:
        default: break;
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

void fus_value_repr(FILE *f, struct fus_value_t value, int indent, int depth, bool is_fusb){
    fus_repr_tabs(f, indent, depth);
    switch(value.type){
        case FUS_TYPE_BIGINT: fprintf(f, "<BIGINT>"); return;
        case FUS_TYPE_STR: fprintf(f, "<STR>"); return;
        case FUS_TYPE_FUN: fprintf(f, "<FUN>"); return;
        case FUS_TYPE_ARR: fus_arr_repr(f, value.u.a, indent, depth, is_fusb);  return;
        case FUS_TYPE_ERR: fprintf(f, "<ERR>"); return;
        case FUS_TYPE_OBJ: fprintf(f, "<OBJ>"); return;
        case FUS_TYPE_VOID: fprintf(f, "%s", "%void"); return;
        case FUS_TYPE_BOOL: fprintf(f, "%s", value.u.b? "%true": "%false"); return;
        case FUS_TYPE_INT: fprintf(f, "%i", value.u.i); return;
        case FUS_TYPE_SYM: fprintf(f, "<SYM: %i>", value.u.y); return;
        default: fprintf(f, "<UNKNOWN: %i>", value.type); return;
    }
}


bool fus_value_is_valid(struct fus_value_t value){
    return value.type > FUS_TYPE_VOID && value.type < FUS_TYPES;
}

