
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
#endif


struct runtime_stack_t *make_runtime_stack(struct value_t *value, struct runtime_stack_t *next){
    struct runtime_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->value = value;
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



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        int debug;
        int verbosity;
        const struct nametable_t *nametable;
        const char *current_action;
        struct runtime_stack_t *stack;
    };
#endif


struct runtime_t *make_runtime(const struct nametable_t *nametable, const char *current_action){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;
    runtime->debug = 0;
    runtime->nametable = nametable;
    runtime->current_action = current_action;
    return runtime;
}

int runtime_step(struct runtime_t *runtime){
    const char *err_msg = "";
    const char *action = runtime->current_action;
    if(runtime->current_action == NULL){err_msg = "NULL action"; goto err;}

    if(runtime->debug){
        char c;
        printf(
            "'q'uit, 'n'ametable, 's'tack, 'd'ebug(%i): ",
            runtime->debug
        );
        while(c = getchar(), c != '\n'){
            if(c == 'q')return -1;
            else if(c == 'n')prettyprint_nametable(runtime->nametable);
            else if(c == 's')prettyprint_runtime_stack(runtime->stack);
            else if(c == 'd')runtime->debug ^= 1;
            else if(c == 'V')runtime->verbosity = (runtime->verbosity + 1) % 2;
        }
    }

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
        } case ACTION_JUMP: case ACTION_SKIP_CODE: {
            runtime->current_action = GET_ACTION_DATA(action, char *);
            goto dont_increment_action;
        } default: break;
    }

    runtime->current_action += get_action_size(*action);
dont_increment_action:
    return 0;
err:
    printf("ERROR: At ");
    print_action(action);
    printf(": %s\n", err_msg);
    return -1;
}

