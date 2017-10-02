
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "code.h"
#include "value.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/


void fus_code_init(struct fus_code_t *code){
    code->refcount = 0;
    code->n_values = 0;
    code->values = NULL;
    code->n_codes = 0;
    code->codes = NULL;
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
    for(j = 0; j < code->n_codes; j++){
        fus_code_detach(code->codes[j], 1);
    }
    free(code->codepoints);
    fus_code_init(code);
}



union fus_codepoint_u fus_codepoint_none(){
    union fus_codepoint_u codepoint;
    codepoint.action = FUS_ACTION_NONE;
    return codepoint;
}
