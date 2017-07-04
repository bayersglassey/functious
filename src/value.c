
#include "util/util.h"
#include "util/string_utils.h"
#include "includes.h"

/*
    A NOTE ON "TERNBOOLS":

    Internally, the code often uses a ternary logic for booleans, using ints.
    These are referred to in the code as "ternbools", and have these values:
     -1: err     (or any negative number)
      0: false
      1: true    (or any positive number)
    If any arguments to an operator of this logic are err, the result is err.
    This matches the behaviour of functious: ",err ,err ==" is ",err"
    That is, TERNBOOL_EQ(-1, -1) is -1.
*/

int ternbool_eq(int x, int y){return x<0? x: y<0? y: x==y;}
int ternbool_ne(int x, int y){return x<0? x: y<0? y: x!=y;}
int ternbool_not(int x){return x<0? x: !x;}
int ternbool_and(int x, int y){return x<0? x: y<0? y: x&&y;}
int ternbool_or(int x, int y){return x<0? x: y<0? y: x||y;}

#if INTERFACE
    enum value_e {
        // First byte is: 00DDTTTT
        // T - type
        // D - data (bool value, whether int is big, etc)
        VALUE_TYPE_ERR,
        VALUE_TYPE_BOOL,
        VALUE_TYPE_INT,
        VALUE_TYPE_SYM,
        VALUE_TYPE_NIL,
        VALUE_TYPE_LIST,
        VALUE_TYPE_OBJ,
        VALUE_TYPE_LAMBDA,
        VALUE_TYPE_STR,
        VALUE_TYPES
    };

#   define VALUE_HEADER_MASK_TYPE   0x0f
#   define VALUE_HEADER_MASK_DATA1  0x10
#   define VALUE_HEADER_MASK_DATA2  0x20

#   define GET_VALUE_HEADER(value) (*(value))
#   define GET_VALUE_TYPE(value) (*(value) & VALUE_HEADER_MASK_TYPE)
#   define GET_VALUE_REFCOUNT(value) (*(int *)((value) + VALUE_REFCOUNT_OFFSET))
#   define GET_VALUE_PAYLOAD(value, T) ((T *)((value) + VALUE_PAYLOAD_OFFSET))
#   define GET_VALUE_DATA1(value)   (GET_VALUE_HEADER(value) & VALUE_HEADER_MASK_DATA1)
#   define GET_VALUE_DATA2(value)   (GET_VALUE_HEADER(value) & VALUE_HEADER_MASK_DATA2)

#   define GET_VALUE_BOOL(value)    GET_VALUE_DATA1(value)
#   define GET_VALUE_INT(value)     GET_VALUE_PAYLOAD(value, union int_t)
#   define GET_VALUE_SYM(value)     GET_VALUE_PAYLOAD(value, struct sym_t)
#   define GET_VALUE_LIST(value)    GET_VALUE_PAYLOAD(value, struct list_t)
#   define GET_VALUE_OBJ(value)     GET_VALUE_PAYLOAD(value, struct obj_t)
#   define GET_VALUE_LAMBDA(value)  GET_VALUE_PAYLOAD(value, struct lambda_t)
#   define GET_VALUE_STR(value)     GET_VALUE_PAYLOAD(value, struct str_t)

#   define SET_VALUE_TRUE(value)    (GET_VALUE_HEADER(value) |= VALUE_HEADER_MASK_DATA1)
#   define SET_VALUE_FALSE(value)   (GET_VALUE_HEADER(value) &= ~VALUE_HEADER_MASK_DATA1)

#   define VALUE_IS(value, type) ((value) != NULL && GET_VALUE_TYPE(value) == type)
#   define VALUE_IS_ERR(value)     VALUE_IS(value, VALUE_TYPE_ERR)
#   define VALUE_IS_BOOL(value)    VALUE_IS(value, VALUE_TYPE_BOOL)
#   define VALUE_IS_INT(value)     VALUE_IS(value, VALUE_TYPE_INT)
#   define VALUE_IS_SYM(value)     VALUE_IS(value, VALUE_TYPE_SYM)
#   define VALUE_IS_NIL(value)     VALUE_IS(value, VALUE_TYPE_NIL)
#   define VALUE_IS_LIST(value)    VALUE_IS(value, VALUE_TYPE_LIST)
#   define VALUE_IS_OBJ(value)     VALUE_IS(value, VALUE_TYPE_OBJ)
#   define VALUE_IS_LAMBDA(value)  VALUE_IS(value, VALUE_TYPE_LAMBDA)
#   define VALUE_IS_STR(value)     VALUE_IS(value, VALUE_TYPE_STR)

#   define VALUE_IS_TRUE(value)    (VALUE_IS(value, VALUE_TYPE_BOOL) && GET_VALUE_BOOL(value))
#   define VALUE_IS_FALSE(value)   (VALUE_IS(value, VALUE_TYPE_BOOL) && !GET_VALUE_BOOL(value))
#endif

const int VALUE_REFCOUNT_OFFSET   = 1;
const int VALUE_PAYLOAD_OFFSET    = 1 + sizeof(int);

size_t get_value_type_size(int type){
    static const size_t VALUE_SIZES[] = {
        0,                                   // ERR
        0,                                   // BOOL
        sizeof(union int_t),                 // INT
        sizeof(const struct name_entry_t *), // SYM
        0,                                   // NIL
        sizeof(struct list_t),               // LIST
        sizeof(struct obj_t),                // OBJ
        sizeof(struct lambda_t),             // LAMBDA
        sizeof(struct str_t)                 // STR
    };
    if(type < 0 || type >= VALUE_TYPES)return 0;
    return VALUE_PAYLOAD_OFFSET + VALUE_SIZES[type];
}
size_t get_value_size(char *value){
    int type = GET_VALUE_TYPE(value);
    return get_value_type_size(type);
}

void attach_value(char *value){
    if(value == NULL)return;
    GET_VALUE_REFCOUNT(value)++;
}

void detach_value(char *value){
    if(value == NULL)return;
    GET_VALUE_REFCOUNT(value)--;
    // IF IT'S ZERO, DESTROY IT
}



/**********
 * SYMBOL *
 **********/


#if INTERFACE
    struct sym_t {
        struct name_entry_t *name;
    };
#endif



/**********
 * LAMBDA *
 **********/

#if INTERFACE
    struct lambda_t {
        const struct lambda_template_t *template;
        char **upvals;
    };
#endif

int init_lambda(struct lambda_t *lambda, const struct lambda_template_t *template){
    lambda->template = template;
    int n_upvals = template->n_upvals;
    char **upvals = malloc(sizeof(*lambda->upvals) * n_upvals);
    for(int i=0; i<n_upvals; i++){
        upvals[i] = make_value_err();
        if(upvals[i] == NULL){
            for(int j=0; j<i; j++){/* free upvals[j] */}
            return -1;
        }
    }
    lambda->upvals = upvals;
    return 0;
}

/********
 * LIST *
 ********/

#if INTERFACE
    struct list_t {
        char *head;
        char *tail;
    };
#endif


void init_list(struct list_t *list, char *head, char *tail){
    list->head = head;
    list->tail = tail;
}

struct list_t *get_list_tail(struct list_t *list){
    char *tail = list->tail;
    return VALUE_IS_LIST(tail)? GET_VALUE_LIST(tail): NULL;
}
struct list_t *get_const_list_tail(const struct list_t *list){
    char *tail = list->tail;
    return VALUE_IS_LIST(tail)? GET_VALUE_LIST(tail): NULL;
}



/**********
 * OBJECT *
 **********/


#if INTERFACE
    struct obj_node_t {
        int refcount;
        const struct name_entry_t *name;
        char *value;
        struct obj_node_t *less;
        struct obj_node_t *more;
    };

    struct obj_t {
        struct obj_node_t *nodes;
    };
#endif


void print_name_entry(const struct name_entry_t *name){
    printf("Name");
    if(name == NULL){printf(" NULL"); return;}
    printf(" sym_i=%i name=\"%s\"", name->sym_i, string_or_NULL(name->name));
}

void init_obj(struct obj_t *obj){
    obj->nodes = NULL;
}

struct obj_node_t *make_obj_node(const struct name_entry_t *name, char *value){
    struct obj_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->refcount = 1;
    node->name = name;
    node->value = value;
    if(value != NULL)attach_value(value);
    node->less = NULL;
    node->more = NULL;
    return node;
}

char *obj_node_get(struct obj_node_t *node, const struct name_entry_t *name){
    int sym_i = name->sym_i;
    while(node != NULL){
        int node_sym_i = node->name->sym_i;
        if(sym_i == node_sym_i){
            return node->value;
        }else if(sym_i < node_sym_i){
            node = node->less;
        }else{
            node = node->more;
        }
    }
    return NULL;
}

struct obj_node_t *obj_node_set(struct obj_node_t *node0, const struct name_entry_t *name, char *value){
    /*
        Right now our algorithm assumes it's setting a different value than was previously
        stored at the given key (that is, sym_i).
        So it allocates a new obj & nodes right from the start.
        We could avoid this by checking whether the value is different, but that might be
        so expensive as to not be worth checking first.
    */

    /*
        NOTE: We can check node0->refcount, and if it's 1, we can update in-place, right?..
    */

    struct obj_node_t *node = node0;
    struct obj_node_t *new_node0 = NULL;
    struct obj_node_t **new_node_ptr = &new_node0;
    int sym_i = name->sym_i;

    while(node != NULL){
        struct obj_node_t *new_node = make_obj_node(node->name, NULL);
        if(new_node == NULL)goto err;

        *new_node_ptr = new_node;
        int node_sym_i = node->name->sym_i;

        if(sym_i <= node_sym_i && node->more != NULL){
            new_node->more = node->more;
            node->more->refcount++;
        }

        if(sym_i >= node_sym_i && node->less != NULL){
            new_node->less = node->less;
            node->less->refcount++;
        }

        if(sym_i == node_sym_i){
            new_node->value = value;
            attach_value(value);
            return new_node0;
        }else{
            new_node->value = node->value;
            attach_value(node->value);
            if(sym_i < node_sym_i){
                node = node->less;
                new_node_ptr = &new_node->less;
            }else{
                node = node->more;
                new_node_ptr = &new_node->more;
            }
        }
    }
    {
        struct obj_node_t *new_node = make_obj_node(name, value);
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

void prettyprint_obj_node(struct obj_node_t *node, int depth){
    if(node == NULL){printf("Node NULL\n"); return;}

    if(node->less != NULL)prettyprint_obj_node(node->less, depth+1);

    for(int i=0; i<depth; i++)printf("  ");
    printf("Node refcount=%i name=", node->refcount);
    print_name_entry(node->name);
    printf(" ");
    print_value(node->value);
    printf("\n");

    if(node->more != NULL)prettyprint_obj_node(node->more, depth+1);
}



/************
 * (BIG)INT *
 ************/

#if INTERFACE
    struct bigint_t {
        // Placeholder for now
        int i;
    };

    union int_t {
        int i;
        struct bigint_t *bigint;
    };
#endif



/*******
 * STR *
 *******/

#if INTERFACE
    struct str_t {
        char *s;
    };
#endif



/****************
 * VALUE MAKERS *
 ****************/

char *make_value_err(){
    const int type = VALUE_TYPE_ERR;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    return value;
}

char *make_value_bool(int b){
    // -1: err
    //  0: false
    //  1: true
    if(b < 0)return make_value_err();
    const int type = VALUE_TYPE_BOOL;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    if(b > 0)SET_VALUE_TRUE(value);
    return value;
}

char *make_value_int(int i){
    const int type = VALUE_TYPE_INT;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    GET_VALUE_INT(value)->i = i;
    return value;
}

char *make_value_sym(struct name_entry_t *name){
    const int type = VALUE_TYPE_SYM;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    GET_VALUE_SYM(value)->name = name;
    return value;
}

char *make_value_nil(){
    const int type = VALUE_TYPE_NIL;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    return value;
}

char *make_value_list(char *val, char *next){
    const int type = VALUE_TYPE_LIST;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    init_list(GET_VALUE_LIST(value), val, next);
    return value;
}

char *make_value_obj(){
    const int type = VALUE_TYPE_OBJ;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    init_obj(GET_VALUE_OBJ(value));
    return value;
}

char *make_value_lambda(const struct lambda_template_t *template){
    const int type = VALUE_TYPE_LAMBDA;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    int e = init_lambda(GET_VALUE_LAMBDA(value), template);
    if(e<0)goto err;
    return value;
err:
    return NULL;
}

char *make_value_str(const char *s){
    const int type = VALUE_TYPE_STR;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    char *s2 = strdup(s);
    if(s2 == NULL){
        // free value
        return NULL;
    }
    GET_VALUE_STR(value)->s = s2;
    return value;
}



/******************
 * VALUE PRINTERS *
 ******************/

int get_new_depth(int depth){
    return depth<0? depth: depth+2;
}
void print_tabs(int depth){
    int tabs = depth / 2;
    for(int i=0; i<tabs; i++)printf("  ");
}
void print_break(int depth){
    if(depth >= 0)printf("\n");
}
void print_separator(int depth){
    if(depth < 0)printf(" ");
    else print_break(depth);
}

void print_int(const union int_t *ii){
    printf("Int");
    if(ii == NULL){printf(" NULL"); return;}
    printf(" i=%i", ii->i);
}
void repr_int(const union int_t *ii){
    printf("%i", ii->i);
}
void print_sym(const struct sym_t *sym){
    printf("Sym");
    if(sym == NULL){printf(" NULL"); return;}
    print_name_entry(sym->name);
}
void repr_sym(const struct sym_t *sym){
    printf("`%s", sym->name->name);
}
void print_list(const struct list_t *list){
    printf("List");
    if(list == NULL){printf(" NULL"); return;}
}
void repr_list(int depth, const struct list_t *list){
    int new_depth = get_new_depth(depth);
    print_tabs(depth); printf("(");
    print_break(depth);
    while(list != NULL){
        repr_value(new_depth, list->head);
        char *tail = list->tail;
        list = VALUE_IS_LIST(tail)? GET_VALUE_LIST(tail): NULL;
        print_separator(depth);
    }
    print_tabs(depth); printf("')");
}
void print_obj(const struct obj_t *obj){
    printf("Obj");
    if(obj == NULL){printf(" NULL"); return;}
    if(obj->nodes == NULL)printf(" Empty");
    else printf(" Non-empty");
}
void repr_obj_node(int depth, const struct obj_node_t *node){
    if(node == NULL)return;
    repr_obj_node(depth, node->less);

    print_separator(depth);
    repr_value(depth, node->value);
    printf(" =.%s", node->name->name);

    repr_obj_node(depth, node->more);
}
void repr_obj(int depth, const struct obj_t *obj){
    int new_depth = get_new_depth(depth);
    print_tabs(depth); printf("($");
    repr_obj_node(new_depth, obj->nodes);
    print_break(depth);
    print_tabs(depth); printf(")");
}
void print_lambda(const struct lambda_t *lambda){
    printf("Lambda");
    if(lambda == NULL){printf(" NULL"); return;}

    const struct lambda_template_t *template = lambda->template;
    printf(" ");
    print_lambda_template(template);
}
void repr_lambda(int depth, const struct lambda_t *lambda){
    int original_depth = depth;
    int new_depth = get_new_depth(depth);
    const struct lambda_template_t *template = lambda->template;
    const struct name_entry_t **upval_names = template->upval_names;
    int n_upvals = template->n_upvals;
    if(n_upvals>0){
        char **upvals = lambda->upvals;
        print_tabs(depth); printf("(");
        print_break(depth);
        for(int i=0; i<n_upvals; i++){
            repr_value(new_depth, upvals[i]);
            printf(" =%s", upval_names[i]->name);
            print_separator(new_depth);
        }

        depth = new_depth;
    }
    if(depth & 1){
        print_tabs(depth); printf("[");
        print_break(depth);
        repr_action_slice(new_depth, template->var_names, template->upval_names, template->action_slices);
        print_break(depth);
        print_tabs(depth); printf("]");
    }else{
        print_tabs(depth);
        printf("[");
        repr_action_slice(-1, template->var_names, template->upval_names, template->action_slices);
        printf("]");
    }
    if(n_upvals>0){
        print_break(original_depth);
        print_tabs(original_depth); printf(")");
    }
}
void print_str(const struct str_t *ss){
    printf("Str");
    if(ss == NULL){printf(" NULL"); return;}
    printf(" s=\"%s\"", string_or_NULL(ss->s));
}
void repr_str(const struct str_t *ss){
    printf("\"%s\"", ss->s);
}

void print_value(const char *value){
    printf("Value");
    if(value == NULL){printf(" NULL"); return;}
    printf(" ");
    switch(GET_VALUE_TYPE(value)){
        case VALUE_TYPE_ERR:    printf("Err"); break;
        case VALUE_TYPE_BOOL:   printf(GET_VALUE_BOOL(value)? "True": "False"); break;
        case VALUE_TYPE_INT:    print_int(GET_VALUE_INT(value)); break;
        case VALUE_TYPE_SYM:    print_sym(GET_VALUE_SYM(value)); break;
        case VALUE_TYPE_NIL:    printf("Nil"); break;
        case VALUE_TYPE_LIST:   print_list(GET_VALUE_LIST(value)); break;
        case VALUE_TYPE_OBJ:    print_obj(GET_VALUE_OBJ(value)); break;
        case VALUE_TYPE_LAMBDA: print_lambda(GET_VALUE_LAMBDA(value)); break;
        case VALUE_TYPE_STR:    print_str(GET_VALUE_STR(value)); break;
        default: printf("Unknown(type=%i header=%i)", GET_VALUE_TYPE(value), GET_VALUE_HEADER(value)); break;
    }
}

void repr_value(int depth, const char *value){
    int type = GET_VALUE_TYPE(value);
    switch(type){
        case VALUE_TYPE_ERR:    print_tabs(depth); printf(",err"); break;
        case VALUE_TYPE_BOOL:   print_tabs(depth); printf(GET_VALUE_BOOL(value)? ",true": ",false"); break;
        case VALUE_TYPE_INT:    print_tabs(depth); repr_int(GET_VALUE_INT(value)); break;
        case VALUE_TYPE_SYM:    print_tabs(depth); repr_sym(GET_VALUE_SYM(value)); break;
        case VALUE_TYPE_NIL:    print_tabs(depth); printf("(')"); break;
        case VALUE_TYPE_LIST:   repr_list(depth, GET_VALUE_LIST(value)); break;
        case VALUE_TYPE_OBJ:    repr_obj(depth, GET_VALUE_OBJ(value)); break;
        case VALUE_TYPE_LAMBDA: repr_lambda(depth, GET_VALUE_LAMBDA(value)); break;
        case VALUE_TYPE_STR:    print_tabs(depth); repr_str(GET_VALUE_STR(value)); break;
        default: abort();
    }
}


/******************
 * VALUE EQUALITY *
 ******************/

int int_eq(const int_t *ii0, const int_t *ii1){return ii0->i == ii1->i;}
int int_lt(const int_t *ii0, const int_t *ii1){return ii0->i < ii1->i;}
int int_gt(const int_t *ii0, const int_t *ii1){return ii0->i > ii1->i;}
int int_le(const int_t *ii0, const int_t *ii1){return !int_gt(ii0, ii1);}
int int_ge(const int_t *ii0, const int_t *ii1){return !int_lt(ii0, ii1);}

int int_pos(const int_t *ii){return +ii->i;}
int int_neg(const int_t *ii){return -ii->i;}
int int_add(const int_t *ii0, const int_t *ii1){return ii0->i + ii1->i;}
int int_sub(const int_t *ii0, const int_t *ii1){return ii0->i - ii1->i;}
int int_mul(const int_t *ii0, const int_t *ii1){return ii0->i * ii1->i;}
int int_div(const int_t *ii0, const int_t *ii1){return INT_QUO(ii0->i, ii1->i);}
int int_mod(const int_t *ii0, const int_t *ii1){return INT_REM(ii0->i, ii1->i);}
int int_pow(const int_t *ii0, const int_t *ii1){return INT_POW(ii0->i, ii1->i);}

int sym_eq(const sym_t *sym0, const sym_t *sym1){return sym0->name->sym_i == sym1->name->sym_i;}

int list_eq(const list_t *list0, const list_t *list1){
    while(list0 != NULL && list1 != NULL){
        int b = value_eq(list0->head, list1->head);
        if(b <= 0)return b;
        list0 = get_const_list_tail(list0);
        list1 = get_const_list_tail(list1);
    }
    return list0 == NULL && list1 == NULL;
}

int obj_eq(const obj_t *obj0, const obj_t *obj1){
    return -1;
}

int lambda_eq(const lambda_t *lambda0, const lambda_t *lambda1){
    const struct lambda_template_t *template0 = lambda0->template;
    const struct lambda_template_t *template1 = lambda1->template;
    if(template0 != template1)return 0;
    char **upvals0 = lambda0->upvals;
    char **upvals1 = lambda1->upvals;
    for(int i = 0; i < template0->n_upvals; i++){
        int b = value_eq(upvals0[i], upvals1[i]);
        if(b <= 0)return b;
    }
    return 1;
}

int str_eq(const str_t *ss0, const str_t *ss1){
    return strcmp(ss0->s, ss1->s) == 0;
}

int value_eq(const char *v0, const char *v1){
    int type0 = GET_VALUE_TYPE(v0);
    int type1 = GET_VALUE_TYPE(v1);
    if(type0 != type1)return 0;
    switch(type0){
        case VALUE_TYPE_ERR: return -1;
        case VALUE_TYPE_BOOL: return GET_VALUE_BOOL(v0) == GET_VALUE_BOOL(v1);
        case VALUE_TYPE_INT: return int_eq(GET_VALUE_INT(v0), GET_VALUE_INT(v1));
        case VALUE_TYPE_SYM: return sym_eq(GET_VALUE_SYM(v0), GET_VALUE_SYM(v1));
        case VALUE_TYPE_NIL: return 1;
        case VALUE_TYPE_LIST: return list_eq(GET_VALUE_LIST(v0), GET_VALUE_LIST(v1));
        case VALUE_TYPE_OBJ: return obj_eq(GET_VALUE_OBJ(v0), GET_VALUE_OBJ(v1));
        case VALUE_TYPE_LAMBDA: return lambda_eq(GET_VALUE_LAMBDA(v0), GET_VALUE_LAMBDA(v1));
        case VALUE_TYPE_STR: return str_eq(GET_VALUE_STR(v0), GET_VALUE_STR(v1));
        default:
            abort();
    }
}
