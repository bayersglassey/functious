#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "str.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_str_init(struct fus_str_t *s){
    s->refcount = 0;
    s->len = 0;
    s->size = 0;
    s->s = NULL;
}

void fus_str_cleanup(struct fus_str_t *s){
    if(s == NULL)return;
    free(s->s);
    fus_str_init(s);
}


