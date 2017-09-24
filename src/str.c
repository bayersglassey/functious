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


DEFINE_FUS_ATTACH(str)
DEFINE_FUS_DETACH(str)


int fus_str_resize(struct fus_str_t *s, int new_size){
    int diff = new_size - s->size;

    char *new_s = realloc(s->s, sizeof(*new_s) * new_size);
    if(new_s == NULL)return 1;

    if(diff > 0){
        for(int j = s->size; j < new_size; j++){
            new_s[j] = '\0';
        }
    }

    s->s = new_s;
    s->size = new_size;

    return 0;
}

