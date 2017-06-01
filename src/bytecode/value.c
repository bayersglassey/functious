
#include "includes.h"
#include "values.h"

#if INTERFACE
    struct int_t {
        int i;
    };

    struct sym_t {
        int sym_i;
    };

    struct str_t {
        char *s;
    };

    struct fun_t {
        int type;
        // if type is FUN_TYPE_LAMBDA, allocate extra space for lambda...
    };

    struct obj_t {
        int type;
        // if type is OBJ_TYPE_SYMDICT, allocate extra space for object...
    };

    struct lambda_t {
        const struct lambda_template_t template;
        struct value_t **upvals;
    };

    struct object_node_t {
        int sym_i;
        struct object_node *less;
        struct object_node *more;
    };

    struct object_t {
        struct object_node_t *nodes;
    };

    struct value_t {
        int type;
        int refcount;
        // allocate extra space for actual value...
    };
#endif
