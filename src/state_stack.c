
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "state_stack.h"
#include "value.h"
#include "nametable.h"




/***************
 * STATE STACK *
 ***************/

void fus_state_stack_init(struct fus_state_stack_t *stack){
    stack->n_values = 0;
    stack->values_size = 0;
    stack->values = NULL;
}

void fus_state_stack_clear(struct fus_state_stack_t *stack){
    /* clears stack without deallocating the array of values */
    for(int i = 0; i < stack->n_values; i++){
        fus_value_detach(stack->values[i], 1);
        stack->values[i] = fus_value_void(0);
    }
    stack->n_values = 0;
}

void fus_state_stack_cleanup(struct fus_state_stack_t *stack){
    if(stack == NULL)return;
    for(int i = 0; i < stack->n_values; i++){
        fus_value_detach(stack->values[i], 1);
        stack->values[i] = fus_value_void(0);
    }
    free(stack->values);
    fus_state_stack_init(stack);
}

int fus_state_stack_resize(struct fus_state_stack_t *stack, int new_n_values){
    int diff = new_n_values - stack->n_values;

    if(diff > 0){
        /* reallocate stack->values, doubling the length of its array until large enough */

        int new_values_size = stack->n_values || 1;
        while(new_values_size < new_n_values)new_values_size *= 2;

        struct fus_value_t *new_values = realloc(
            stack->values, sizeof(*new_values) * new_values_size);
        if(new_values == NULL)return 1;

        for(int i = stack->values_size; i < new_values_size; i++){
            new_values[i] = fus_value_void(0);
        }

        stack->values = new_values;
        stack->values_size = new_values_size;
    }

    if(diff < 0){
        for(int i = stack->n_values + diff; i < stack->n_values; i++){
            fus_value_detach(stack->values[i], 1);
        }
    }

    stack->n_values = new_n_values;
    return 0;
}

bool fus_state_stack_match_signature(struct fus_state_stack_t *stack, int signature_len, const char *signature){
    /*
        Expects a stack signature, that is, a string whose characters
        represent types.
        The string represents the stack (with TOS at right).
    */
    if(signature_len > stack->n_values)return false;
    for(int i = 0; i < signature_len; i++){
        char c = signature[signature_len - 1 - i];
        enum fus_type_e type = fus_type_from_c(c);
        struct fus_value_t value = stack->values[stack->n_values - 1 - i];
        if(c != '*' && type != value.type)return false;
    }
    return true;
}

void fus_state_stack_print_signature(FILE *file, struct fus_state_stack_t *stack){
    for(int i = 0; i < stack->n_values; i++){
        struct fus_value_t value = stack->values[i];
        fputc(fus_type_to_c(value.type), file);
    }
}

void fus_state_stack_print(FILE *file, struct fus_state_stack_t *stack){
    fprintf(file, "state_stack");
    if(stack == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " %i / %i values", stack->n_values, stack->values_size);
}

