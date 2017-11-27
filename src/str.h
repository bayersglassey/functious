#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include <stdbool.h>
#include "nametable.h"
#include "action_info.h"

struct fus_str_t {

    /* whether or not we "own" s (and are managing its memory) */
    bool own;

    int refcount;
    int start;
    int end;
    char *s;
};


void fus_str_init(struct fus_str_t *s);
void fus_str_cleanup(struct fus_str_t *s);
void fus_str_attach(struct fus_str_t *s, int refcount);
bool fus_str_detach(struct fus_str_t *s, int refcount, bool free_if_no_refs);

struct fus_str_t *fus_str_create(char *s, bool own);

struct fus_action_info_t;
void fus_str_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_str_t *s, int indent, int depth, bool is_fusb);

int fus_str_len(struct fus_str_t *s);

#endif