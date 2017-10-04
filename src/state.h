#ifndef _FUS_STATE_H_
#define _FUS_STATE_H_


#include <stdio.h>

#include "state_stack.h"
#include "value.h"


struct fus_state_t {
    FILE *stderr;
    struct fus_nametable_t *nametable;
    struct fus_state_stack_t stack;
    struct fus_state_stack_t var_env;
    struct fus_state_stack_t upval_env;

    int errors;
    const char *last_error;

    // some kind of stats object...
};



void fus_state_init(struct fus_state_t *state, FILE *stderr, struct fus_nametable_t *nametable);
void fus_state_cleanup(struct fus_state_t *state);
void fus_state_print(struct fus_state_t *state, FILE *file);

int fus_state_push(struct fus_state_t *state, struct fus_value_t value);
int fus_state_pop(struct fus_state_t *state, struct fus_value_t *value_ptr);
int fus_state_dup(struct fus_state_t *state);
int fus_state_drop(struct fus_state_t *state);
int fus_state_swap(struct fus_state_t *state);
int fus_state_push_int(struct fus_state_t *state, int i);
int fus_state_pop_int(struct fus_state_t *state, int *i);

int fus_state_test_suite();

#endif