
#include "../util/string_utils.h"
#include "includes.h"
#include "values.h"

#define VALUE_TYPE_NONE   0
#define VALUE_TYPE_INT    1
#define VALUE_TYPE_STR    2
#define VALUE_TYPE_SYM    3
#define VALUE_TYPE_FUN    4
#define VALUE_TYPE_OBJ    5
#define VALUE_TYPE_LIST   6
#define VALUE_TYPE_BOOL   7

#if INTERFACE
    struct lambda_t {
        const struct lambda_template_t *template;
        struct value_t **upvals;
    };

    struct stack_node_t {
        int refcount;
        struct value_t *value;
        struct stack_node_t *next;
    };

    struct stack_t {
        struct stack_node_t *nodes;
    };

    struct object_node_t {
        int refcount;
        int sym_i;
        struct value_t *value;
        struct object_node_t *less;
        struct object_node_t *more;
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




/**********
 * LAMBDA *
 **********/

void init_lambda(struct lambda_t *lambda, const struct lambda_template_t *template){
    lambda->template = template;
    lambda->upvals = malloc(sizeof(*lambda->upvals) * template->n_upvals);
    // CALLER SHOULD INITIALIZE THE UPVALS RIGHT AWAY! AND CHECK THEM FOR NULL
}



/*********
 * STACK *
 *********/

void init_stack(struct stack_t *stack){
    stack->nodes = NULL;
}

struct stack_node_t *make_stack_node(struct value_t *value, struct stack_node_t *next){
    struct stack_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->value = value;
    node->next = next;
    return node;
}



/**********
 * OBJECT *
 **********/

void init_object(struct object_t *object){
    object->nodes = NULL;
}

struct object_node_t *make_object_node(int sym_i, struct value_t *value){
    struct object_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->refcount = 1;
    node->sym_i = sym_i;
    node->value = value;
    if(value != NULL)attach_value(value);
    node->less = NULL;
    node->more = NULL;
    return node;
}

struct value_t *object_node_get(struct object_node_t *node, int sym_i){
    while(node != NULL){
        if(sym_i == node->sym_i){
            return node->value;
        }else if(sym_i < node->sym_i){
            node = node->less;
        }else{
            node = node->more;
        }
    }
    return NULL;
}

struct object_node_t *object_node_set(struct object_node_t *node0, int sym_i, struct value_t *value){
    /*
        Right now our algorithm assumes it's setting a different value than was previously
        stored at the given key (that is, sym_i).
        So it allocates a new object & nodes right from the start.
        We could avoid this by checking whether the value is different, but that might be
        so expensive as to not be worth checking first.
    */

    /*
        NOTE: We can check node0->refcount, and if it's 1, we can update in-place, right?..
    */

    struct object_node_t *node = node0;
    struct object_node_t *new_node0 = NULL;
    struct object_node_t **new_node_ptr = &new_node0;

    while(node != NULL){
        struct object_node_t *new_node = make_object_node(node->sym_i, NULL);
        if(new_node == NULL)goto err;

        *new_node_ptr = new_node;

        if(sym_i <= node->sym_i && node->more != NULL){
            new_node->more = node->more;
            node->more->refcount++;
        }

        if(sym_i >= node->sym_i && node->less != NULL){
            new_node->less = node->less;
            node->less->refcount++;
        }

        if(sym_i == node->sym_i){
            new_node->value = value;
            attach_value(value);
            return new_node0;
        }else{
            new_node->value = node->value;
            attach_value(node->value);
            if(sym_i < node->sym_i){
                node = node->less;
                new_node_ptr = &new_node->less;
            }else{
                node = node->more;
                new_node_ptr = &new_node->more;
            }
        }
    }
    {
        struct object_node_t *new_node = make_object_node(sym_i, value);
        if(new_node == NULL)goto err;

        *new_node_ptr = new_node;
        return new_node0;
    }
err:
    // *** TODO: FREE NEW_NODE0 AND ALL *NEW* NODES UNDER IT...
    // ...oh man, so we have to be able to tell new ones from old ones?..
    // ...I guess we do that by traversing node_node0 and node0 in tandem
    return NULL;
}

void prettyprint_object_node(struct object_node_t *node, int depth){
    if(node == NULL){printf("Node NULL\n"); return;}

    if(node->less != NULL)prettyprint_object_node(node->less, depth+1);

    for(int i=0; i<depth; i++)printf("  ");
    printf("Node refcount=%i sym_i=%i ", node->refcount, node->sym_i);
    print_value(node->value);
    printf("\n");

    if(node->more != NULL)prettyprint_object_node(node->more, depth+1);
}



/*********
 * VALUE *
 *********/

void attach_value(struct value_t *value){
    if(value == NULL)return;
    value->refcount++;
}

void detach_value(struct value_t *value){
    if(value == NULL)return;
    value->refcount--;
    // IF IT'S ZERO, DESTROY IT
}

/*****************
 * VALUE GETTERS *
 *****************/

struct int_t *value_int(struct value_t *value){
    return (struct int_t *)((char *)value + sizeof(struct value_t));
}const struct int_t *const_value_int(const struct value_t *value){
    return (struct int_t *)((char *)value + sizeof(struct value_t));
}

struct str_t *value_str(struct value_t *value){
    return (struct str_t *)((char *)value + sizeof(struct value_t));
}const struct str_t *const_value_str(const struct value_t *value){
    return (struct str_t *)((char *)value + sizeof(struct value_t));
}

struct sym_t *value_sym(struct value_t *value){
    return (struct sym_t *)((char *)value + sizeof(struct value_t));
}const struct sym_t *const_value_sym(const struct value_t *value){
    return (struct sym_t *)((char *)value + sizeof(struct value_t));
}

struct fun_t *value_fun(struct value_t *value){
    return (struct fun_t *)((char *)value + sizeof(struct value_t));
}const struct fun_t *const_value_fun(const struct value_t *value){
    return (struct fun_t *)((char *)value + sizeof(struct value_t));
}

struct obj_t *value_obj(struct value_t *value){
    return (struct obj_t *)((char *)value + sizeof(struct value_t));
}const struct obj_t *const_value_obj(const struct value_t *value){
    return (struct obj_t *)((char *)value + sizeof(struct value_t));
}



/****************
 * VALUE MAKERS *
 ****************/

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



/******************
 * VALUE PRINTERS *
 ******************/

void print_int(const struct int_t *ii){
    printf("Int");
    if(ii == NULL){printf(" NULL"); return;}
    printf(" i=%i", ii->i);
}
void print_str(const struct str_t *ss){
    printf("Str");
    if(ss == NULL){printf(" NULL"); return;}
    printf(" s=\"%s\"", string_or_NULL(ss->s));
}
void print_sym(const struct sym_t *sym){
    printf("Sym");
    if(sym == NULL){printf(" NULL"); return;}
    printf(" sym_i=%i name=\"%s\"", sym->sym_i, string_or_NULL(sym->name));
}
void print_fun(const struct fun_t *fun){
    printf("Fun");
    if(fun == NULL){printf(" NULL"); return;}
    printf(" type=%i", fun->type);
}
void print_obj(const struct obj_t *obj){
    printf("Obj");
    if(obj == NULL){printf(" NULL"); return;}
    printf(" type=%i", obj->type);
}

void print_value(const struct value_t *value){
    printf("Value");
    if(value == NULL){printf(" NULL"); return;}
    printf(" ");
    switch(value->type){
        case VALUE_TYPE_NONE: printf("None"); break;
        case VALUE_TYPE_INT: print_int(const_value_int(value)); break;
        case VALUE_TYPE_STR: print_str(const_value_str(value)); break;
        case VALUE_TYPE_SYM: print_sym(const_value_sym(value)); break;
        case VALUE_TYPE_FUN: print_fun(const_value_fun(value)); break;
        case VALUE_TYPE_OBJ: print_obj(const_value_obj(value)); break;
        default: printf("Unknown(%i)", value->type); break;
    }
}

