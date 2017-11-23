#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "str.h"
#include "util/string_utils.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_str_init(struct fus_str_t *s){
    s->refcount = 0;
    s->len = 0;
    s->s = NULL;
}

void fus_str_cleanup(struct fus_str_t *s){
    if(s == NULL)return;
    free(s->s);
    fus_str_init(s);
}


void fus_str_attach(struct fus_str_t *s, int refcount){
    if(s == NULL)return;
    s->refcount += refcount;
}

bool fus_str_detach(struct fus_str_t *s, int refcount){
    if(s == NULL)return false;
    s->refcount -= refcount;
    if(s->refcount < 0){
        fprintf(stderr, "WARNING: Negative str refcount: %i - %i = %i\n",
            s->refcount + refcount, refcount, s->refcount);
    }
    if(s->refcount <= 0){
        fus_str_cleanup(s);
        free(s);
        return true;
    }
    return false;
}



struct fus_str_t *fus_str_create(const char *s){
    struct fus_str_t *ss = malloc(sizeof(*ss));
    if(ss == NULL)return NULL;

    fus_str_init(ss);

    if(s != NULL){
        ss->len = strlen(s);
        ss->s = strndup(s, ss->len);
        if(ss->s == NULL){
            free(ss);
            return NULL;
        }
    }

    return ss;
}


void fus_str_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_str_t *s, int indent, int depth, bool is_fusb){
    fprintf(f, "\"");
    if(s != NULL){
        fprintf(f, "<%i> ", s->refcount);
        fprintf(f, "%s", s->s);
    }
    fprintf(f, "\"");
}
