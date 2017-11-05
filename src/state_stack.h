#ifndef _FUS_STATE_STACK_H_
#define _FUS_STATE_STACK_H_


#include <stdio.h>
#include <stdbool.h>

#include "value.h"


struct fus_state_stack_t {
    int n_values;
    int values_size;
    struct fus_value_t *values;
};


void fus_state_stack_init(struct fus_state_stack_t *stack);
void fus_state_stack_clear(struct fus_state_stack_t *stack);
void fus_state_stack_cleanup(struct fus_state_stack_t *stack);
int fus_state_stack_resize(struct fus_state_stack_t *stack, int new_n_values);
int fus_state_stack_push(struct fus_state_stack_t *stack, struct fus_value_t value);
int fus_state_stack_pop(struct fus_state_stack_t *stack, struct fus_value_t *value_ptr);
void fus_state_stack_get(struct fus_state_stack_t *stack, int i, struct fus_value_t *value_ptr);
void fus_state_stack_set(struct fus_state_stack_t *stack, int i, struct fus_value_t value);
bool fus_state_stack_match_signature(struct fus_state_stack_t *stack, int signature_len, const char *signature);
void fus_state_stack_print_signature(FILE *file, struct fus_state_stack_t *stack);
void fus_state_stack_print(FILE *file, struct fus_state_stack_t *stack);

#endif