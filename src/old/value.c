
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
        VALUE_TYPE_VOID,
        VALUE_TYPE_ERR,
        VALUE_TYPE_BOOL,
        VALUE_TYPE_INT,
        VALUE_TYPE_SYM,
        VALUE_TYPE_PAIR,
        VALUE_TYPE_OBJ,
        VALUE_TYPE_ARR,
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
#   define GET_VALUE_PAIR(value)    GET_VALUE_PAYLOAD(value, struct pair_t)
#   define GET_VALUE_OBJ(value)     GET_VALUE_PAYLOAD(value, struct obj_t)
#   define GET_VALUE_ARR(value)     GET_VALUE_PAYLOAD(value, struct arr_t)
#   define GET_VALUE_LAMBDA(value)  GET_VALUE_PAYLOAD(value, struct lambda_t)
#   define GET_VALUE_STR(value)     GET_VALUE_PAYLOAD(value, struct str_t)

#   define SET_VALUE_TRUE(value)    (GET_VALUE_HEADER(value) |= VALUE_HEADER_MASK_DATA1)
#   define SET_VALUE_FALSE(value)   (GET_VALUE_HEADER(value) &= ~VALUE_HEADER_MASK_DATA1)

#   define VALUE_IS(value, type) ((value) != NULL && GET_VALUE_TYPE(value) == type)
#   define VALUE_IS_VOID(value)    VALUE_IS(value, VALUE_TYPE_VOID)
#   define VALUE_IS_ERR(value)     VALUE_IS(value, VALUE_TYPE_ERR)
#   define VALUE_IS_BOOL(value)    VALUE_IS(value, VALUE_TYPE_BOOL)
#   define VALUE_IS_INT(value)     VALUE_IS(value, VALUE_TYPE_INT)
#   define VALUE_IS_SYM(value)     VALUE_IS(value, VALUE_TYPE_SYM)
#   define VALUE_IS_PAIR(value)    VALUE_IS(value, VALUE_TYPE_PAIR)
#   define VALUE_IS_OBJ(value)     VALUE_IS(value, VALUE_TYPE_OBJ)
#   define VALUE_IS_ARR(value)     VALUE_IS(value, VALUE_TYPE_ARR)
#   define VALUE_IS_LAMBDA(value)  VALUE_IS(value, VALUE_TYPE_LAMBDA)
#   define VALUE_IS_STR(value)     VALUE_IS(value, VALUE_TYPE_STR)

#   define VALUE_IS_TRUE(value)    (VALUE_IS(value, VALUE_TYPE_BOOL) && GET_VALUE_BOOL(value))
#   define VALUE_IS_FALSE(value)   (VALUE_IS(value, VALUE_TYPE_BOOL) && !GET_VALUE_BOOL(value))
#endif

const int VALUE_REFCOUNT_OFFSET   = 1;
const int VALUE_PAYLOAD_OFFSET    = 1 + sizeof(int);

size_t get_value_type_size(int type){
    static const size_t VALUE_SIZES[] = {
        0,                                   // VOID
        0,                                   // ERR
        0,                                   // BOOL
        sizeof(union int_t),                 // INT
        sizeof(const struct name_entry_t *), // SYM
        sizeof(struct pair_t),               // PAIR
        sizeof(struct obj_t),                // OBJ
        sizeof(struct arr_t),                // ARR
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

int sym_eq(const sym_t *sym0, const sym_t *sym1){return sym0->name->sym_i == sym1->name->sym_i;}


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
            return 1;
        }
    }
    lambda->upvals = upvals;
    return 0;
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


/********
 * PAIR *
 ********/

#if INTERFACE
    struct pair_t {
        char *tos;
        char *nos;
    };
#endif


int pair_eq(const pair_t *pair0, const pair_t *pair1){
    if((pair0 == NULL || pair1 == NULL) && pair0 != pair1)return  0;
    int eq_tos = value_eq(pair0->tos, pair1->tos);
    if(eq_tos <= 0)return eq_tos;
    int eq_nos = value_eq(pair0->nos, pair1->nos);
    return eq_nos;
}


/**********
 * OBJECT *
 **********/


#if INTERFACE
    struct obj_item_t {
        // value can be NULL as a result of "..x" operator, but we
        // basically expect to put a new value back in right away...
        const struct name_entry_t *name;
        char *value;
    };

    struct obj_t {
        int n_items;
        struct obj_item_t *items;
    };
#endif


struct obj_t *make_obj(int n_items){
    struct obj_t *obj = malloc(sizeof(*obj));
    if(obj == NULL)return obj;
    if(init_obj(obj, n_items))return NULL;
    return obj;
}

int init_obj(struct obj_t *obj, int n_items){
    obj->n_items = n_items;
    if(n_items == 0)obj->items = NULL;
    else{
        obj->items = malloc(sizeof(*obj->items) * n_items);
        if(obj->items == NULL)return 1;
        for(int i = 0; i < n_items; i++){
            obj->items[i].name = NULL;
            obj->items[i].value = NULL;
        }
    }
    return 0;
}

char *obj_get(struct obj_t *obj, const struct name_entry_t *name){
    for(int i = 0; i < obj->n_items; i++){
        struct obj_item_t item = obj->items[i];
        if(item.name == name)return item.value;
    }
    return NULL;
}

int obj_set(struct obj_t *obj, const struct name_entry_t *name, char *value){

    for(int i = 0; i < obj->n_items; i++){
        struct obj_item_t *item = &obj->items[i];
        if(item->name == name){
            char *old_value = item->value;
            item->value = value;
            attach_value(value);
            detach_value(old_value);
            return 0;
        }
    }

    int new_n_items = obj->n_items + 1;
    struct obj_item_t *new_items = realloc(obj->items, sizeof(*new_items) * new_n_items);
    if(new_items == NULL)return 1;

    new_items[new_n_items - 1].name = name;
    new_items[new_n_items - 1].value = value;
    attach_value(value);

    obj->items = new_items;
    obj->n_items = new_n_items;
    return 0;
}


int obj_eq(const obj_t *obj0, const obj_t *obj1){
    if(obj0 == NULL || obj1 == NULL)return -1;
    if(obj0 == obj1)return 1;
    struct obj_item_t *items0 = obj0->items;
    struct obj_item_t *items1 = obj1->items;
    int n_items0 = obj0->n_items;
    int n_items1 = obj1->n_items;
    struct obj_item_t *items0_end = items0 + n_items0;
    struct obj_item_t *items1_end = items1 + n_items1;
    while(items0 < items0_end && items1 < items1_end){
        if(items0->value == NULL)items0++;
        else if(items1->value == NULL)items1++;
        else{
            if(items0->name != items1->name)return 0;
            int eq_values = value_eq(items0->value, items1->value);
            if(eq_values <= 0)return eq_values;
            items0++;
            items1++;
        }
    }
    return 1;
}


/*********
 * ARRAY *
 *********/

#if INTERFACE
    struct arr_t {
        char **values;
        int n_values;

        /*
            The section of memory enclosed by the arr's 'start' and 'end' indices
            represents the actual array as seen by Functious.
            The sections of memory on either side (from index 0 to start, and from
            end - 1 to n_values - 1) must contain NULLs.

            This allows us to push/pop from either end of the array without always
            needing to reallocate memory.

            THE EXTERNAL INTERFACE:
                int init_arr(arr, n_values); // n_values passed to arr_hint below
                int cleanup_arr(arr);
                int arr_hint(arr, n_values); // n_values is just a hint about how many elements will be used
                int arr_len(arr);
                int arr_push_l(arr, value);
                int arr_push_r(arr, value);
                int arr_push_many_l(arr, values, n_values);
                int arr_push_many_r(arr, values, n_values);
                int arr_pop_l(arr, value);
                int arr_pop_r(arr, value);
                value arr_get(arr, index);
                int arr_set(arr, index, value);
                int arr_concat(arr0, arr1); // modifies arr0, concatenating arr1 onto it

                // the following (and perhaps other arr functions) should be unsafe, or
                // have unsafe versions, so we can separate bounds checking from the actions
                // themselves:
                int arr_dup(arr);
                int arr_drop(arr);
                int arr_swap(arr);
                int arr_nip(arr);
                int arr_tuck(arr);
                int arr_over(arr);

        int start;
        int end;

        */

        /*
            TODO: SLICES

            arr objects form doubly-linked lists, with all nodes in the list sharing
            the same 'values' pointer.

            The first arr in the list (the "most prev" one) is considered the owner
            of the shared pointer.
            The others may be referred to as "slices".

            The section of memory enclosed by the owner's 'start' and 'end' indices
            represents the actual array as seen by Functious.
            The sections of memory on either side (from index 0 to start, and from
            end - 1 to n_values - 1) must contain NULLs.

            The 'start's and 'end's of the slices (the non-owner arrs in the list)
            must all fall within the owner's 'start' and 'end'.

            If any slice wants to modify the shared memory, it must make its own
            copy of the data and "unhook" itself from the linked list, becoming an
            owner comprising a singleton linked list.

            If the owner wants to modify the shared memory, or when the owner is
            about to be freed, all the slices must make their own copies of the data
            and unhook from the list, becoming owners comprising singleton lists.
            (The original list is "disbanded".)

        struct arr_t *prev;
        struct arr_t *next;

        */
    };
#endif

/* Only every grow array memory, never shrink it! */
#define ARR_RESIZE_NOSHRINK 0

int arr_resize(struct arr_t *arr, int n_values, bool shift){
    int diff = n_values - arr->n_values;

    #if ARR_RESIZE_NOSHRINK
        if(diff < 0)return 0;
    #endif

    if(shift && diff < 0){
        for(int i = 0; i < arr->n_values + diff; i++){
            arr->values[i] = arr->values[i - diff];
        }
    }

    if(n_values == 0)arr->values = NULL;
    else{
        char **values = realloc(arr->values, sizeof(*arr->values) * n_values);
        if(values == NULL)return 1;
        for(int i = arr->n_values; i < n_values; i++){
            values[i] = NULL;
        }
        arr->values = values;
    }
    arr->n_values = n_values;

    if(shift && diff > 0){
        for(int i = arr->n_values - 1; i >= diff; i--){
            arr->values[i] = arr->values[i - diff];
        }
    }

    return 0;
}

#define arr_resize_left(arr, n_values) arr_resize(arr, n_values, 1)
#define arr_resize_right(arr, n_values) arr_resize(arr, n_values, 0)

int arr_push_l(struct arr_t *arr, char *value){
    int set_pos = 0;

    RET_IF_NZ(arr_resize_left(arr, arr->n_values+1));

    char *old_value = arr->values[set_pos];
    arr->values[set_pos] = value;
    attach_value(value);
    detach_value(old_value);

    return 0;
}

int arr_push_r(struct arr_t *arr, char *value){
    int set_pos = arr->n_values;

    RET_IF_NZ(arr_resize_right(arr, arr->n_values+1));

    char *old_value = arr->values[set_pos]; // !!!
    arr->values[set_pos] = value;
    attach_value(value);
    detach_value(old_value);

    return 0;
}

char *arr_pop_l(struct arr_t *arr){
    int get_pos = 0;
    char *value = arr_get(arr, get_pos);
    if(value == NULL)return NULL; // ???
    if(arr_resize_left(arr, arr->n_values-1))return NULL;
    return value;
}

char *arr_pop_r(struct arr_t *arr){
    int get_pos = arr->n_values - 1;
    char *value = arr_get(arr, get_pos);
    if(value == NULL)return NULL; // ???
    if(arr_resize_right(arr, arr->n_values-1))return NULL;
    return value;
}

int arr_dup(struct arr_t *arr){
    char *value = arr_pop_r(arr);
    if(value == NULL)return 1;
    if(arr_push_r(arr, value) || arr_push_r(arr, value))return 1;
    return 0;
}

int arr_drop(struct arr_t *arr){
    char *value = arr_pop_r(arr);
    if(value == NULL)return 1;
    return 0;
}

int arr_swap(struct arr_t *arr){
    char *value0 = arr_pop_r(arr);
    if(value0 == NULL)return 1;
    char *value1 = arr_pop_r(arr);
    if(value1 == NULL)return 1;
    if(arr_push_r(arr, value0) || arr_push_r(arr, value1))return 1;
    return 0;
}

int arr_nip(struct arr_t *arr){
    char *value0 = arr_pop_r(arr);
    if(value0 == NULL)return 1;
    char *value1 = arr_pop_r(arr);
    if(value1 == NULL)return 1;
    if(arr_push_r(arr, value0))return 1;
    return 0;
}

int arr_tuck(struct arr_t *arr){
    char *value0 = arr_pop_r(arr);
    if(value0 == NULL)return 1;
    char *value1 = arr_pop_r(arr);
    if(value1 == NULL)return 1;
    if(arr_push_r(arr, value0) || arr_push_r(arr, value1) || arr_push_r(arr, value0))return 1;
    return 0;
}

int arr_over(struct arr_t *arr){
    char *value0 = arr_pop_r(arr);
    if(value0 == NULL)return 1;
    char *value1 = arr_pop_r(arr);
    if(value1 == NULL)return 1;
    if(arr_push_r(arr, value1) || arr_push_r(arr, value0) || arr_push_r(arr, value1))return 1;
    return 0;
}

struct arr_t *make_arr(int n_values){
    struct arr_t *arr = malloc(sizeof(*arr));
    if(arr == NULL)return NULL;
    if(init_arr(arr, n_values))return NULL;
    return arr;
}

int init_arr(struct arr_t *arr, int n_values){
    arr->values = NULL;
    arr->n_values = 0;
    return arr_resize_right(arr, n_values);
}

char *arr_get(struct arr_t *arr, int i){
    if(i < 0 || i >= arr->n_values)return NULL;
    return arr->values[i];
}

int arr_len(struct arr_t *arr){
    return arr->n_values;
}

int arr_set(struct arr_t *arr, int i, char *value){
    if(i < 0 || i >= arr->n_values)return 1;
    char *old_value = arr->values[i];
    arr->values[i] = value;
    attach_value(value);
    detach_value(old_value);
    return 0;
}

int arr_concat(struct arr_t *arr0, struct arr_t *arr1){
    int len0 = arr_len(arr0);
    int len1 = arr_len(arr1);
    int new_len = len0 + len1;
    RET_IF_NZ(arr_resize_right(arr0, new_len));
    for(int i = 0; i < len1; i++){
        arr0->values[len0 + i] = arr1->values[i];
    }
    return 0;
}

int arr_eq(const arr_t *arr0, const arr_t *arr1){
    if(arr0 == NULL || arr1 == NULL)return -1;
    if(arr0 == arr1)return 1;
    char **values0 = arr0->values;
    char **values1 = arr1->values;
    int n_values0 = arr0->n_values;
    int n_values1 = arr1->n_values;
    char **values0_end = values0 + n_values0;
    char **values1_end = values1 + n_values1;
    while(values0 < values0_end && values1 < values1_end){
        int eq_values = value_eq(*values0, *values1);
        if(eq_values <= 0)return eq_values;
        values0++;
        values1++;
    }
    return 1;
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


/*******
 * STR *
 *******/

#if INTERFACE
    struct str_t {
        char *s;
    };
#endif

int str_len(const str_t *ss){
    return strlen(ss->s);
}

int str_eq(const str_t *ss0, const str_t *ss1){
    return strcmp(ss0->s, ss1->s) == 0;
}


/****************
 * VALUE MAKERS *
 ****************/

char *make_value_void(){
    const int type = VALUE_TYPE_VOID;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    return value;
}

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

char *make_value_pair(char *tos, char *nos){
    const int type = VALUE_TYPE_PAIR;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    struct pair_t *pair = GET_VALUE_PAIR(value);
    pair->tos = tos;
    pair->nos = nos;
    return value;
}

char *make_value_obj(int n_items){
    const int type = VALUE_TYPE_OBJ;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    if(init_obj(GET_VALUE_OBJ(value), n_items))return NULL;
    return value;
}

char *make_value_arr(int n_values){
    const int type = VALUE_TYPE_ARR;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    if(init_arr(GET_VALUE_ARR(value), n_values))return NULL;
    return value;
}

char *make_value_lambda(const struct lambda_template_t *template){
    const int type = VALUE_TYPE_LAMBDA;
    char *value = malloc(get_value_type_size(type));
    if(value == NULL)return NULL;
    GET_VALUE_HEADER(value) = type;
    if(init_lambda(GET_VALUE_LAMBDA(value), template))return NULL;
    return value;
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
    print_name_entry(stdout, sym->name);
}
void repr_sym(const struct sym_t *sym){
    printf("`%s", sym->name->name);
}
void print_pair(const struct pair_t *pair){
    printf("Pair");
    if(pair == NULL){printf(" NULL"); return;}
}
void repr_pair(int depth, const struct pair_t *pair){
    int new_depth = get_new_depth(depth);
    print_tabs(depth); printf("(");
    print_break(depth);
    {
        repr_value(new_depth, pair->nos);
        print_separator(depth);
        repr_value(new_depth, pair->tos);
        print_separator(depth);
    }
    print_tabs(depth); printf("=,,)");
}
void print_obj(const struct obj_t *obj){
    printf("Obj");
    if(obj == NULL){printf(" NULL"); return;}
    printf(" (%i)", obj->n_items);
}
void repr_obj(int depth, const struct obj_t *obj){
    int new_depth = get_new_depth(depth);
    print_tabs(depth); printf("($");

    int n_items = obj->n_items;
    for(int i = 0; i < n_items; i++){
        struct obj_item_t item = obj->items[i];
        print_separator(new_depth);
        repr_value(new_depth, item.value);
        printf(" =.%s", item.name->name);
    }

    print_break(depth);
    print_tabs(depth); printf(")");
}
void print_arr(const struct arr_t *arr){
    printf("Arr");
    if(arr == NULL){printf(" NULL"); return;}
    printf(" (%i)", arr->n_values);
}
void repr_arr(int depth, const struct arr_t *arr){
    int new_depth = get_new_depth(depth);
    print_tabs(depth); printf("('");

    int n_values = arr->n_values;
    for(int i = 0; i < n_values; i++){
        char *value = arr->values[i];
        print_separator(new_depth);
        repr_value(new_depth, value);
        printf(" =>>");
    }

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
    const char *s = ss->s;
    char c;
    printf("\"");
    while(c = *s, c != '\0'){
        // We don't support a lot of escape characters for now; if we start
        // supporting more, we have to make sure the compiler's parse_string
        // supports the same ones (this function and that one are supposed
        // to be more-or-less inverses)
        if(c == '\\')printf("\\\\");
        else if(c == '"')printf("\\\"");
        else if(c == '\n')printf("\\n");
        else if(c == '\t')printf("\\t");
        else printf("%c", c);
        s++;
    }
    printf("\"");
}

void print_value(const char *value){
    printf("Value");
    if(value == NULL){printf(" NULL"); return;}
    printf(" ");
    switch(GET_VALUE_TYPE(value)){
        case VALUE_TYPE_VOID:   printf("Void"); break;
        case VALUE_TYPE_ERR:    printf("Err"); break;
        case VALUE_TYPE_BOOL:   printf(GET_VALUE_BOOL(value)? "True": "False"); break;
        case VALUE_TYPE_INT:    print_int(GET_VALUE_INT(value)); break;
        case VALUE_TYPE_SYM:    print_sym(GET_VALUE_SYM(value)); break;
        case VALUE_TYPE_PAIR:   print_pair(GET_VALUE_PAIR(value)); break;
        case VALUE_TYPE_OBJ:    print_obj(GET_VALUE_OBJ(value)); break;
        case VALUE_TYPE_ARR:    print_arr(GET_VALUE_ARR(value)); break;
        case VALUE_TYPE_LAMBDA: print_lambda(GET_VALUE_LAMBDA(value)); break;
        case VALUE_TYPE_STR:    print_str(GET_VALUE_STR(value)); break;
        default: printf("Unknown(type=%i header=%i)", GET_VALUE_TYPE(value), GET_VALUE_HEADER(value)); break;
    }
}

void repr_value(int depth, const char *value){
    int type = GET_VALUE_TYPE(value);
    switch(type){
        case VALUE_TYPE_VOID:   print_tabs(depth); printf("%%void"); break;
        case VALUE_TYPE_ERR:    print_tabs(depth); printf("%%err"); break;
        case VALUE_TYPE_BOOL:   print_tabs(depth); printf(GET_VALUE_BOOL(value)? "%%true": "%%false"); break;
        case VALUE_TYPE_INT:    print_tabs(depth); repr_int(GET_VALUE_INT(value)); break;
        case VALUE_TYPE_SYM:    print_tabs(depth); repr_sym(GET_VALUE_SYM(value)); break;
        case VALUE_TYPE_PAIR:   repr_pair(depth, GET_VALUE_PAIR(value)); break;
        case VALUE_TYPE_OBJ:    repr_obj(depth, GET_VALUE_OBJ(value)); break;
        case VALUE_TYPE_ARR:    repr_arr(depth, GET_VALUE_ARR(value)); break;
        case VALUE_TYPE_LAMBDA: repr_lambda(depth, GET_VALUE_LAMBDA(value)); break;
        case VALUE_TYPE_STR:    print_tabs(depth); repr_str(GET_VALUE_STR(value)); break;
        default: abort();
    }
}


/******************
 * VALUE EQUALITY *
 ******************/

int value_eq(const char *v0, const char *v1){
    if(v0 == NULL || v1 == NULL)return -1;
    int type0 = GET_VALUE_TYPE(v0);
    int type1 = GET_VALUE_TYPE(v1);
    if(type0 != type1)return 0;
    switch(type0){
        case VALUE_TYPE_VOID: return 1;
        case VALUE_TYPE_ERR: return -1;
        case VALUE_TYPE_BOOL: return GET_VALUE_BOOL(v0) == GET_VALUE_BOOL(v1);
        case VALUE_TYPE_INT: return int_eq(GET_VALUE_INT(v0), GET_VALUE_INT(v1));
        case VALUE_TYPE_SYM: return sym_eq(GET_VALUE_SYM(v0), GET_VALUE_SYM(v1));
        case VALUE_TYPE_PAIR: return pair_eq(GET_VALUE_PAIR(v0), GET_VALUE_PAIR(v1));
        case VALUE_TYPE_OBJ: return obj_eq(GET_VALUE_OBJ(v0), GET_VALUE_OBJ(v1));
        case VALUE_TYPE_ARR: return arr_eq(GET_VALUE_ARR(v0), GET_VALUE_ARR(v1));
        case VALUE_TYPE_LAMBDA: return lambda_eq(GET_VALUE_LAMBDA(v0), GET_VALUE_LAMBDA(v1));
        case VALUE_TYPE_STR: return str_eq(GET_VALUE_STR(v0), GET_VALUE_STR(v1));
        default:
            abort();
    }
}

/**************
 * VALUE COPY *
 **************/

char *copy_value(char *value){
    if(value == NULL)return NULL;
    int type = GET_VALUE_TYPE(value);
    switch(type){
        case VALUE_TYPE_VOID: return value; // assumes it's not possible to mutate void values
        case VALUE_TYPE_ERR: return value; // assumes it's not possible to mutate err values
        case VALUE_TYPE_BOOL: return make_value_bool(GET_VALUE_BOOL(value));
        case VALUE_TYPE_INT: return make_value_int(GET_VALUE_INT(value)->i);
        case VALUE_TYPE_SYM: return make_value_sym(GET_VALUE_SYM(value)->name);
        case VALUE_TYPE_PAIR: return make_value_pair(GET_VALUE_PAIR(value)->tos, GET_VALUE_PAIR(value)->nos);
        case VALUE_TYPE_OBJ: {
            struct obj_t *obj = GET_VALUE_OBJ(value);
            char *new_value = make_value_obj(obj->n_items);
            if(new_value == NULL)return NULL;
            struct obj_t *new_obj = GET_VALUE_OBJ(new_value);
            {
                int n_items = obj->n_items;
                for(int i = 0; i < n_items; i++){
                    struct obj_item_t item = obj->items[i];
                    new_obj->items[i] = item;
                    attach_value(item.value);
                }
            }
            return new_value;
        }
        case VALUE_TYPE_ARR: {
            struct arr_t *arr = GET_VALUE_ARR(value);
            char *new_value = make_value_arr(arr->n_values);
            if(new_value == NULL)return NULL;
            struct arr_t *new_arr = GET_VALUE_ARR(new_value);
            {
                int n_values = arr->n_values;
                for(int i = 0; i < n_values; i++){
                    char *value = arr->values[i];
                    new_arr->values[i] = value;
                    attach_value(value);
                }
            }
            return new_value;
        }
        case VALUE_TYPE_LAMBDA: {
            struct lambda_t *lambda = GET_VALUE_LAMBDA(value);
            char *new_value = make_value_lambda(lambda->template);
            if(new_value == NULL)return NULL;
            struct lambda_t *new_lambda = GET_VALUE_LAMBDA(new_value);
            {
            }
            return new_value;
        }
        case VALUE_TYPE_STR: return make_value_str(GET_VALUE_STR(value)->s);
        default: return NULL;
    }
}

