
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "code.h"
#include "value.h"


/*******************
 * CODEPOINT UTILS *
 *******************/

union fus_codepoint_u fus_codepoint_none(){
    union fus_codepoint_u codepoint;
    codepoint.action = FUS_ACTION_NONE;
    return codepoint;
}


/*********************
 * MEMORY MANAGEMENT *
 *********************/


void fus_code_init(struct fus_code_t *code){
    code->refcount = 0;
    code->n_values = 0;
    code->values = NULL;
    code->codepoints_size = 0;
    code->n_codepoints = 0;
    code->codepoints = NULL;
}

void fus_code_cleanup(struct fus_code_t *code){
    if(code == NULL)return;
    int j;
    for(j = 0; j < code->n_values; j++){
        fus_value_detach(code->values[j], 1);
    }
    free(code->codepoints);
    fus_code_init(code);
}


/****************
 * CODE EDITING *
 ****************/

int fus_code_push_codepoint(struct fus_code_t *code, union fus_codepoint_u codepoint){
    /* !!! THIS IS DUPE CODE OF FUS_STATE_PUSH_FRAME() -- PLEASE FACTOR */
    int new_n_codepoints = code->n_codepoints + 1;
    if(new_n_codepoints > code->codepoints_size){
        union fus_codepoint_u *new_codepoints = realloc(code->codepoints, sizeof(*new_codepoints) * new_n_codepoints);
        if(new_codepoints == NULL)return 1;
        code->codepoints_size = new_n_codepoints;
        code->codepoints = new_codepoints;
    }
    code->n_codepoints = new_n_codepoints;
    code->codepoints[new_n_codepoints - 1] = codepoint;
    return 0;
}

int fus_code_push_action(struct fus_code_t *code, enum fus_action_e action){
    union fus_codepoint_u codepoint;
    codepoint.action = action;
    return fus_code_push_codepoint(code, codepoint);
}

int fus_code_push_arg(struct fus_code_t *code, int arg){
    union fus_codepoint_u codepoint;
    codepoint.arg = arg;
    return fus_code_push_codepoint(code, codepoint);
}


