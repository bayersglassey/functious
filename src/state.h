#ifndef _FUS_STATE_H_
#define _FUS_STATE_H_


#include <stdio.h>

#include "value2.h"


struct fus_state_stack_entry_t {
    struct fus_value_t *value;
};

struct fus_state_stack_t {
    int n_entries; /* number of active entries */
    int entries_size; /* number of entries allocated */
    struct fus_state_stack_entry_t *entries;
};


struct fus_state_env_entry_t {
    struct name_entry_t *name;
    struct fus_value_t *value;
};

struct fus_state_env_t {
    int n_entries; /* number of active entries */
    int entries_size; /* number of entries allocated */
    struct fus_state_env_entry_t *entries;
};


struct fus_state_t {
    FILE *stderr;
    struct fus_nametable_t *nametable;
    struct fus_state_stack_t stack;
    struct fus_state_env_t var_env;
    struct fus_state_env_t upval_env;

    int errors;
    const char *last_error;

    // some kind of stats object...
};

#endif