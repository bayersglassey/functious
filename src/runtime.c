
#include <stdbool.h>
#include "includes.h"



/*********
 * STACK *
 *********/

#if INTERFACE
    struct runtime_stack_t {
        char *value;
        struct runtime_stack_t *next;
    };

    struct runtime_code_stack_t {
        const struct action_slice_t *action_slices;
        const char *action;
        struct runtime_code_stack_t *next;
    };
#endif


struct runtime_stack_t *make_runtime_stack(char *value, struct runtime_stack_t *next){
    struct runtime_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->value = value;
    stack->next = next;
    return stack;
}
struct runtime_code_stack_t *make_runtime_code_stack(const struct action_slice_t *action_slices, struct runtime_code_stack_t *next){
    struct runtime_code_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->action_slices = action_slices;
    stack->action = (action_slices == NULL)? NULL: action_slices->actions;
    stack->next = next;
    return stack;
}

struct runtime_stack_t *pop_runtime_stack(struct runtime_stack_t *stack){
    if(stack == NULL)return NULL;
    struct runtime_stack_t *next = stack->next;
    // free stack
    return next;
}
struct runtime_code_stack_t *pop_runtime_code_stack(struct runtime_code_stack_t *stack){
    if(stack == NULL)return NULL;
    struct runtime_code_stack_t *next = stack->next;
    // free stack
    return next;
}

void prettyprint_runtime_stack(struct runtime_stack_t *stack){
    printf("Stack:\n");
    while(stack != NULL){
        printf("  ");
        print_value(stack->value);
        printf("\n");
        stack = stack->next;
    }
}
void prettyprint_runtime_code_stack(struct runtime_code_stack_t *stack){
    printf("CodeStack:\n");
    while(stack != NULL){
        printf("  ");
        print_action(stack->action);
        printf("\n");
        stack = stack->next;
    }
}



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        int debug;
        int verbosity;
        const struct nametable_t *nametable;
        struct runtime_code_stack_t *code_stack;
        struct runtime_stack_t *stack;
    };
#endif


struct runtime_t *make_runtime(const struct nametable_t *nametable, const struct action_slice_t *action_slices){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)goto err;
    struct runtime_code_stack_t *code_stack = make_runtime_code_stack(action_slices, NULL);
    if(code_stack == NULL)goto err;
    runtime->debug = 0;
    runtime->verbosity = 0;
    runtime->nametable = nametable;
    runtime->code_stack = code_stack;
    runtime->stack = NULL;
    return runtime;
err:
    return NULL;
}

int runtime_step(struct runtime_t *runtime){
    const char *err_msg = "";
    struct runtime_code_stack_t *code_stack = runtime->code_stack;
    if(code_stack == NULL){err_msg = "NULL code_stack"; goto err;}
    const struct action_slice_t *action_slice = code_stack->action_slices;
    if(action_slice == NULL){err_msg = "NULL action_slice"; goto err;}
    const char *action = code_stack->action;
    if(action == NULL){err_msg = "NULL action"; goto err;}
    size_t action_size = get_action_size(*action);

    if(runtime->debug){
        char c;
        printf(
            "'q'uit, 'n'ametable, 's'tack, 'c'ode stack, 'd'ebug(%i): ",
            runtime->debug
        );
        while(c = getchar(), c != '\n'){
            if(c == 'q')return -1;
            else if(c == 'n')prettyprint_nametable(runtime->nametable);
            else if(c == 's')prettyprint_runtime_stack(runtime->stack);
            else if(c == 'c')prettyprint_runtime_code_stack(runtime->code_stack);
            else if(c == 'd')runtime->debug ^= 1;
            else if(c == 'V')runtime->verbosity = (runtime->verbosity + 1) % 2;
        }
    }

    printf("RUNNING ACTION: "); print_action(action); printf("\n");

    switch(*action){
        case ACTION_NONE: {
            break;
        } case ACTION_APPLY: {
            break;
        } case ACTION_MKLAMBDA: {
            break;
        } case ACTION_LITERAL: {
            char *value = GET_ACTION_DATA(action, char *);
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_COMMENT: {
            break;
        }

        #define CASE_ACTION_MKVALUE(value) { \
            if((value) == NULL){err_msg = "Could not allocate memory for value"; goto err;} \
            struct runtime_stack_t *new_stack = make_runtime_stack((value), runtime->stack); \
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;} \
            runtime->stack = new_stack; \
        }
        case ACTION_ERR: {
            char *value = make_value_err();
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_TRUE: {
            char *value = make_value_bool(1);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_FALSE: {
            char *value = make_value_bool(0);
            CASE_ACTION_MKVALUE(value);
            break;
        }

        case ACTION_SETPROPDEF: {
            break;
        } case ACTION_SETPROP: {
            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "NULL stack"; goto err;}
            struct runtime_stack_t *stack1 = stack0->next;
            if(stack1 == NULL){err_msg = "single-element stack"; goto err;}
            char *value0 = stack0->value;
            char *value1 = stack1->value;

            char *new_value = make_value_obj();
            if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;}

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            struct obj_node_t *new_node = obj_node_set(
                GET_VALUE_OBJ(value1)->nodes,
                name,
                value0
            );
            GET_VALUE_OBJ(new_value)->nodes = new_node;

            detach_value(value1);
            stack1->value = new_value;
            runtime->stack = pop_runtime_stack(stack0);
            break;
        } case ACTION_GETPROPDEF: {
            break;
        } case ACTION_GETPROP: {
            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "NULL stack"; goto err;}
            char *value0 = stack0->value;

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            char *value = obj_node_get(
                GET_VALUE_OBJ(value0)->nodes,
                name
            );

            if(value == NULL){
                value = make_value_err();
                if(value == NULL){err_msg = "Could not allocate memory for value"; goto err;}
            }else attach_value(value);

            detach_value(value0);
            stack0->value = value;
            break;
        } case ACTION_SETVAR: {
            break;
        } case ACTION_GETVAR: {
            break;
        } case ACTION_GETUPVAL: {
            break;
        } case ACTION_PROP: {
            break;
        } case ACTION_DUP: {
            if(runtime->stack == NULL){err_msg = "Tried to dup a NULL stack"; goto err;}
            char *value = runtime->stack->value;
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_DROP: {
            if(runtime->stack == NULL){err_msg = "Tried to drop a NULL stack"; goto err;}
            detach_value(runtime->stack->value);
            runtime->stack = pop_runtime_stack(runtime->stack);
            break;
        } case ACTION_SWAP: {
            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "Tried to swap a NULL stack"; goto err;}
            struct runtime_stack_t *stack1 = stack0->next;
            if(stack1 == NULL){err_msg = "Tried to swap a single-element stack"; goto err;}
            stack0->next = stack1->next;
            stack1->next = stack0;
            runtime->stack = stack1;
            break;
        } case ACTION_THENELSE: {
            /*
            if(runtime->stack == NULL){err_msg = "Tried to drop a NULL stack"; goto err;}
            char *value = runtime->stack->value;
            runtime->stack = runtime->stack->next;
            struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
            */
            break;
        } case ACTION_PRINT: {
            if(runtime->stack == NULL){err_msg = "Tried to print a NULL stack"; goto err;}
            print_value(runtime->stack->value);
            printf("\n");
            detach_value(runtime->stack->value);
            runtime->stack = pop_runtime_stack(runtime->stack);
            break;
        } case ACTION_PRINTSTACK: {
            prettyprint_runtime_stack(runtime->stack);
            break;
        } case ACTION_BREAKPOINT: {
            runtime->debug ^= 1;
            break;
        } case ACTION_ASSERT: {
            // ???
            break;
        } case ACTION_MKOBJ: {
            char *value = make_value_obj();
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_MKLIST: {
            break;
        } case ACTION_HEAD: {
            break;
        } case ACTION_TAIL: {
            break;
        } case ACTION_PUSH: {
            break;
        } case ACTION_POP: {
            break;
        } case ACTION_EQ: {
            break;
        }

        #define CASE_ACTION_IS(type) { \
            if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;} \
            char *value = runtime->stack->value; \
            char *new_value = make_value_bool(VALUE_IS(value, type)); \
            detach_value(value); \
            runtime->stack->value = new_value; \
        }
        case ACTION_IS_INT: {
            CASE_ACTION_IS(VALUE_TYPE_INT);
            break;
        } case ACTION_IS_STR: {
            CASE_ACTION_IS(VALUE_TYPE_STR);
            break;
        } case ACTION_IS_SYM: {
            CASE_ACTION_IS(VALUE_TYPE_SYM);
            break;
        } case ACTION_IS_LAMBDA: {
            CASE_ACTION_IS(VALUE_TYPE_LAMBDA);
            break;
        } case ACTION_IS_OBJ: {
            CASE_ACTION_IS(VALUE_TYPE_OBJ);
            break;
        } case ACTION_IS_LIST: {
            CASE_ACTION_IS(VALUE_TYPE_LIST);
            break;
        } case ACTION_IS_BOOL: {
            CASE_ACTION_IS(VALUE_TYPE_BOOL);
            break;
        } case ACTION_IS_ERR: {
            CASE_ACTION_IS(VALUE_TYPE_ERR);
            break;
        }

        case ACTION_IS_EMPTY: {
            if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;}
            char *value = runtime->stack->value;
            char *new_value = !VALUE_IS_LIST(value)?
                make_value_err()
            :
                make_value_bool(!(GET_VALUE_HEADER(value) & VALUE_HEADER_MASK_DATA1))
            ;
            detach_value(value);
            // attach_value(new_value);
            runtime->stack->value = new_value;
            break;
        } case ACTION_REC: {
            break;
        } case ACTION_FUNCTIOUS: {
            break;
        } case ACTION_VERSION: {
            break;
        } default: {
            err_msg = "Unrecognized action";
            goto err;
        }
    }

    action += action_size;
    if(action >= action_slice->actions + action_slice->actions_len){
        action_slice = action_slice->next;
        if(action_slice != NULL){
            code_stack->action_slices = action_slice;
            code_stack->action = action_slice->actions;
            return 0;
        }else{
            code_stack = code_stack->next;
            runtime->code_stack = code_stack;
        }
        return 0;
    }else{
        code_stack->action = action;
        return 0;
    }
err:
    printf("ERROR: At ");
    print_action(action);
    printf(": %s\n", err_msg);
    return -1;
}

