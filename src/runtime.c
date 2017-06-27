
#include <stdbool.h>
#include "includes.h"



/*********
 * STACK *
 *********/

#if INTERFACE
    struct runtime_stack_t {
        struct value_t *value;
        struct runtime_stack_t *next;
    };

    struct runtime_code_stack_t {
        const struct action_slice_t *action_slices;
        const char *action;
        struct runtime_code_stack_t *next;
    };
#endif


struct runtime_stack_t *make_runtime_stack(struct value_t *value, struct runtime_stack_t *next){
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
        case ACTION_DUP: {
            if(runtime->stack == NULL){err_msg = "Tried to dup a NULL stack"; goto err;}
            struct value_t *value = runtime->stack->value;
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_DROP: {
            if(runtime->stack == NULL){err_msg = "Tried to drop a NULL stack"; goto err;}
            runtime->stack = runtime->stack->next;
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
        } case ACTION_LITERAL: {
            struct value_t *value = GET_ACTION_DATA(action, struct value_t *);
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_THENELSE: {
            /*
            if(runtime->stack == NULL){err_msg = "Tried to drop a NULL stack"; goto err;}
            struct value_t *value = runtime->stack->value;
            runtime->stack = runtime->stack->next;
            struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
            */
            break;
        } case ACTION_PRINT: {
            if(runtime->stack == NULL){err_msg = "Tried to print a NULL stack"; goto err;}
            print_value(runtime->stack->value);
            printf("\n");
            runtime->stack = runtime->stack->next;
            break;
        } case ACTION_BREAKPOINT: {
            runtime->debug ^= 1;
        } case ACTION_PRINTSTACK: {
            prettyprint_runtime_stack(runtime->stack);
            break;
        } default: break;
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

