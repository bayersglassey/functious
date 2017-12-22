#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "str.h"
#include "value.h"
#include "value_header.h"
#include "util/string_utils.h"



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_str_init(struct fus_str_t *s){
    fus_value_header_init(&s->header);
    s->start = 0;
    s->end = 0;
    s->s = NULL;
}

void fus_str_cleanup(struct fus_str_t *s){
    if(s == NULL)return;
    free(s->s);
    fus_str_init(s);
}


void fus_str_attach(struct fus_str_t *s, int refcount){
    if(s == NULL)return;
    s->header.refcount += refcount;
}

bool fus_str_detach(struct fus_str_t *s, int refcount, bool free_if_no_refs){
    if(s == NULL)return false;
    s->header.refcount -= refcount;
    if(s->header.refcount < 0){
        fprintf(stderr, "WARNING: Negative str refcount: %i - %i = %i\n",
            s->header.refcount + refcount, refcount, s->header.refcount);
    }
    if(free_if_no_refs && s->header.refcount <= 0){
        fus_str_cleanup(s);
        free(s);
        return true;
    }
    return false;
}



struct fus_str_t *fus_str_create(char *s, bool dup){
    struct fus_str_t *ss = malloc(sizeof(*ss));
    if(ss == NULL)return NULL;

    fus_str_init(ss);

    if(s != NULL){
        int len = strlen(s);
        ss->end = len;
        if(dup){
            s = strndup(s, len);
            if(s == NULL){
                free(ss);
                return NULL;
            }
        }
        ss->s = s;
    }

    return ss;
}


void fus_str_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_str_t *s, int indent, int depth, bool is_fusb){
    fprintf(f, "\"");
    if(s != NULL){
        fprintf(f, "<%i>", s->header.refcount);
        fprintf(f, "%s", s->s);
    }
    fprintf(f, "\"");
}


int fus_str_len(struct fus_str_t *s){
    return s->end - s->start;
}

