
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "code.h"
#include "value2.h"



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
        fus_value_detach(code->values[j]);
    }
    for(j = 0; j < code->n_codes; j++){
        fus_code_detach(code->codes[j]);
    }
    free(code->codepoints);
    fus_code_init(code);
}

DEFINE_FUS_ATTACH(code)
DEFINE_FUS_DETACH(code)


int fus_code_resize_values(struct fus_code_t *code, int new_n_values){
    int diff = new_n_values - code->n_values;

    struct fus_value_t *new_values = realloc(code->values, sizeof(*new_values) * new_n_values);
    if(new_values == NULL)return 1;

    if(diff > 0){
        for(int j = code->n_values; j < new_n_values; j++){
            new_values[j] = fus_value_void();
        }
    }

    code->values = new_values;
    code->n_values = new_n_values;

    return 0;
}

int fus_code_resize_codes(struct fus_code_t *code, int new_n_codes){
    int diff = new_n_codes - code->n_codes;

    struct fus_code_t **new_codes = realloc(code->codes, sizeof(*new_codes) * new_n_codes);
    if(new_codes == NULL)return 1;

    if(diff > 0){
        for(int j = code->n_codes; j < new_n_codes; j++){
            new_codes[j] = NULL;
        }
    }

    code->codes = new_codes;
    code->n_codes = new_n_codes;

    return 0;
}

int fus_code_resize_codepoints(struct fus_code_t *code, int new_codepoints_size){
    int diff = new_codepoints_size - code->codepoints_size;

    union fus_codepoint_u *new_codepoints = realloc(code->codepoints, sizeof(*new_codepoints) * new_codepoints_size);
    if(new_codepoints == NULL)return 1;

    if(diff > 0){
        for(int j = code->codepoints_size; j < new_codepoints_size; j++){
            new_codepoints[j] = fus_codepoint_none();
        }
    }

    code->codepoints = new_codepoints;
    code->codepoints_size = new_codepoints_size;

    return 0;
}

union fus_codepoint_u fus_codepoint_none(){
    union fus_codepoint_u codepoint;
    codepoint.action = FUS_ACTION_NONE;
    return codepoint;
}
