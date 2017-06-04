
#include "../util/string_utils.h"
#include "includes.h"
#include "values.h"

#if INTERFACE
    struct lambda_t {
        const struct lambda_template_t *template;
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

    struct int_t {
        int i;
    };

    struct sym_t {
        int sym_i;
        const char *name;
    };

    struct str_t {
        char *s;
    };

    struct fun_t {
        int type;
        union {
            struct lambda_t lambda;
        } data;
    };

    struct obj_t {
        int type;
        union {
            struct object_t *object;
        } data;
    };

    struct value_t {
        int type;
        int refcount;
        // allocate extra space for actual value...
    };
#endif


void init_lambda(struct lambda_t *lambda, const struct lambda_template_t *template){
    lambda->template = template;
    lambda->upvals = malloc(sizeof(*lambda->upvals) * template->upvals_len);
    // CALLER SHOULD INITIALIZE THE UPVALS RIGHT AWAY! AND CHECK THEM FOR NULL
}

void init_object(struct object_t *object){
    object->nodes = NULL;
}



struct int_t *value_int(struct value_t *value){
    return (struct int_t *)((char *)value + sizeof(struct value_t));
}

struct str_t *value_str(struct value_t *value){
    return (struct str_t *)((char *)value + sizeof(struct value_t));
}

struct sym_t *value_sym(struct value_t *value){
    return (struct sym_t *)((char *)value + sizeof(struct value_t));
}

struct fun_t *value_fun(struct value_t *value){
    return (struct fun_t *)((char *)value + sizeof(struct value_t));
}

struct obj_t *value_obj(struct value_t *value){
    return (struct obj_t *)((char *)value + sizeof(struct value_t));
}


struct value_t *make_value_int(int i){
    struct value_t *value = malloc(sizeof(*value) + sizeof(struct int_t));
    if(value == NULL)return NULL;
    value->type = VALUE_TYPE_INT;
    value_int(value)->i = i;
    return value;
}

struct value_t *make_value_sym(int sym_i, const char *name){
    struct sym_t *sym;
    struct value_t *value = malloc(sizeof(*value) + sizeof(struct sym_t));
    if(value == NULL)return NULL;
    value->type = VALUE_TYPE_SYM;
    sym = value_sym(value);
    sym->sym_i = sym_i;
    sym->name = name;
    return value;
}

struct value_t *make_value_str(const char *s){
    char *s2;
    struct value_t *value = malloc(sizeof(*value) + sizeof(struct str_t));
    if(value == NULL)return NULL;
    s2 = strdup(s);
    if(s2 == NULL){
        free(value);
        return NULL;
    }
    value->type = VALUE_TYPE_STR;
    value_str(value)->s = s2;
    return value;
}

struct value_t *make_value_fun(int type){
    struct fun_t *fun;
    struct value_t *value = malloc(sizeof(*value) + sizeof(struct fun_t));
    if(value == NULL)return NULL;
    value->type = VALUE_TYPE_FUN;
    fun = value_fun(value);
    fun->type = type;
    if(type == FUN_TYPE_LAMBDA){
        fun->data.lambda.template = NULL;
        fun->data.lambda.upvals = NULL;
    }
    return value;
}

struct value_t *make_value_obj(int type){
    struct obj_t *obj;
    struct value_t *value = malloc(sizeof(*value) + sizeof(struct obj_t));
    if(value == NULL)return NULL;
    value->type = VALUE_TYPE_OBJ;
    obj = value_obj(value);
    obj->type = type;
    if(type == OBJ_TYPE_OBJECT){
        init_object(obj->data.object);
    }
    return value;
}


#define VALUE_TYPE_NONE   0
#define VALUE_TYPE_INT    1
#define VALUE_TYPE_STR    2
#define VALUE_TYPE_SYM    3
#define VALUE_TYPE_FUN    4
#define VALUE_TYPE_OBJ    5
#define VALUE_TYPE_LIST   6
#define VALUE_TYPE_BOOL   7

void print_int(struct int_t *ii){
    printf("Int");
    if(ii == NULL){printf(" NULL"); return;}
    printf(" i=%i", ii->i);
}
void print_str(struct str_t *ss){
    printf("Str");
    if(ss == NULL){printf(" NULL"); return;}
    printf(" s=\"%s\"", string_or_NULL(ss->s));
}
void print_sym(struct sym_t *sym){
    printf("Sym");
    if(sym == NULL){printf(" NULL"); return;}
    printf(" %s(%i)", string_or_NULL(sym->name), sym->sym_i);
}
void print_fun(struct fun_t *fun){
    printf("Fun");
    if(fun == NULL){printf(" NULL"); return;}
    printf(" type=%i", fun->type);
}
void print_obj(struct obj_t *obj){
    printf("Obj");
    if(obj == NULL){printf(" NULL"); return;}
    printf(" type=%i", obj->type);
}

void print_value(struct value_t *value){
    printf("Value");
    if(value == NULL){printf(" NULL"); return;}
    printf(" ");
    switch(value->type){
        case VALUE_TYPE_NONE: printf("None"); break;
        case VALUE_TYPE_INT: print_int(value_int(value)); break;
        case VALUE_TYPE_STR: print_str(value_str(value)); break;
        case VALUE_TYPE_SYM: print_sym(value_sym(value)); break;
        case VALUE_TYPE_FUN: print_fun(value_fun(value)); break;
        case VALUE_TYPE_OBJ: print_obj(value_obj(value)); break;
        default: printf("Unknown(%i)", value->type); break;
    }
}

