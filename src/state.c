
#include <stdio.h>
#include <stdbool.h>
#include "includes.h"
#include "util/util.h"


#if INTERFACE
    struct fus_state_t {
        FILE *stderr;
        struct nametable_t *nametable;
        struct arr_t *stack;
        struct obj_t *env;
        // some kind of stats object...
    };
#endif

#define PRINT_STATE_ERR(state, err_type, err_msg) fprintf(state->stderr, "STATE ERROR: " err_type ": " err_msg "\n")

struct fus_state_t *make_fus_state(){
    struct fus_state_t *state = malloc(sizeof(*state));
    if(state == NULL)return NULL;
    state->stderr = stderr;
    state->nametable = make_nametable();
    state->stack = make_arr(0);
    state->env = make_obj(0);
    if(state->nametable == NULL || state->stack == NULL || state->env == NULL)return NULL;
    return state;
}

int fus_state_dup(struct fus_state_t *state){
    int state_len = arr_len(state->stack);
    if(state_len < 1){
        PRINT_STATE_ERR(state, "DUP", "stack size < 1");
        return 1;
    }
    RET_IF_NZ(arr_dup(state->stack));
    return 0;
}

int fus_state_drop(struct fus_state_t *state){
    int state_len = arr_len(state->stack);
    if(state_len < 1){
        PRINT_STATE_ERR(state, "DUP", "stack size < 1");
        return 1;
    }
    RET_IF_NZ(arr_drop(state->stack));
    return 0;
}

int fus_state_swap(struct fus_state_t *state){
    int state_len = arr_len(state->stack);
    if(state_len < 2){
        PRINT_STATE_ERR(state, "DUP", "stack size < 2");
        return 1;
    }
    RET_IF_NZ(arr_swap(state->stack));
    return 0;
}

int fus_state_push_int(struct fus_state_t *state, int i){
    char *value = make_value_int(i);
    if(value == NULL)return 1;
    RET_IF_NZ(arr_push_r(state->stack, value));
    return 0;
}

int fus_state_pop_int(struct fus_state_t *state, int *i){
    char *value = arr_pop_r(state->stack);
    if(value == NULL)return 1;
    if(!VALUE_IS_INT(value)){
        PRINT_STATE_ERR(state, "POP_INT", "not an int");
        return 1;
    }
    *i = GET_VALUE_INT(value)->i;
    return 0;
}


