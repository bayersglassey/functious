
#include <stdbool.h>
#include "includes.h"
#include "util/util.h"


#if INTERFACE
    struct fus_state_t {
        FILE *stderr;
        struct nametable_t *nametable;
        struct arr_t stack;
        struct obj_t env;
        // some kind of stats object...
    };
#endif


int fus_state_dup(struct fus_state_t *state){
    int state_len = arr_len(&state->stack);
    if(state_len < 1){
        fprintf(state->stderr, "ERROR: state stack length < 1\n");
        return 1;
    }
    
    return 0;
}

int fus_state_drop(struct fus_state_t *state){
    int state_len = arr_len(&state->stack);
    if(state_len < 1){
        fprintf(state->stderr, "ERROR: state stack length < 1\n");
        return 1;
    }
    
    return 0;
}

int fus_state_swap(struct fus_state_t *state){
    int state_len = arr_len(&state->stack);
    if(state_len < 2){
        fprintf(state->stderr, "ERROR: state stack length < 2\n");
        return 1;
    }
    
    return 0;
}

int fus_state_push_int(struct fus_state_t *state, int i){
    
    return 0;
}

int fus_state_pop_int(struct fus_state_t *state, int *i){
    
    return 0;
}


