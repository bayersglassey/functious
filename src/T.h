
/*

    This file contains a bunch of macros in which "T" always refers to
    one of the native Functious types (str, int, sym, etc).

    It's used to handle boilerplate function definitions.

*/



#ifndef _FUS_T_H
#define _FUS_T_H

#include <stdbool.h>


#define DECLARE_FUS_ATTACH(T) void fus_##T##_attach(struct fus_##T##_t *x);
#define DEFINE_FUS_ATTACH(T) void fus_##T##_attach(struct fus_##T##_t *x){ \
    x->refcount++; \
}

#define DECLARE_FUS_DETACH(T) bool fus_##T##_detach(struct fus_##T##_t *x);
#define DEFINE_FUS_DETACH(T) bool fus_##T##_detach(struct fus_##T##_t *x){ \
    x->refcount--; \
    if(x->refcount == 0){ \
        fus_##T##_cleanup(x); \
        free(x); \
        return true; \
    } \
    return false; \
}


#define DECLARE_FUS_RESIZE (T, t, array, size, zero) int fus_##T##_resize_##array(struct fus_##T##_t *t, int new_##size);
#define DEFINE_FUS_RESIZE (T, t, array, size, zero) int fus_##T##_resize_##array(struct fus_##T##_t *t, int new_##size){ \
    int diff = new_##size - t->size; \
    \
    char *new_##array = realloc(t->array, sizeof(*new_##array) * new_##size); \
    if(new_##array == NULL)return 1; \
    \
    if(diff > 0){ \
        for(int j = t->size; j < new_##size; j++){ \
            new_##array[j] = zero; \
        } \
    } \
    \
    t->array = new_##array; \
    t->size = new_##size; \
    \
    return 0; \
}


#endif