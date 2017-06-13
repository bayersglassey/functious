
#include "includes.h"



/*********
 * STACK *
 *********/

#if INTERFACE
    struct runtime_stack_t {
        struct value_t *value;
        struct runtime_stack_t *next;
    };
#endif


struct runtime_stack_t *make_runtime_stack(struct value_t *value, struct runtime_stack_t *next){
    struct runtime_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->value = value;
    stack->next = next;
    return stack;
}



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        const struct nametable_t *nametable;
        const char *current_action;
        struct runtime_stack_t *stack;
    };
#endif


struct runtime_t *make_runtime(const struct nametable_t *nametable, const char *current_action){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;
    runtime->nametable = nametable;
    runtime->current_action = current_action;
    return runtime;
}

int step_runtime(struct runtime_t *runtime){
    const char *err_msg = "";
    const char *action = runtime->current_action;
    if(runtime->current_action == NULL){err_msg = "NULL action"; goto err;}
    switch(*action){
        case ACTION_DUP:
            if(runtime->stack == NULL){err_msg = "Tried to dup a NULL stack"; goto err;}
            struct runtime_stack_t *new_stack = make_runtime_stack(runtime->stack->value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(new_stack->value);
            runtime->stack = new_stack;
            break;
        default: break;
    }
    return 0;
err:
    printf("ERROR: At ");
    print_action(action);
    printf(": %s\n", err_msg);
    return -1;
}

