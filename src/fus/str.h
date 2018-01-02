#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include <stdbool.h>

#include "value.h"
#include "value_header.h"


struct fus_str_t;

void fus_str_init(struct fus_str_t *s);
void fus_str_cleanup(struct fus_str_t *s);
void fus_str_attach(struct fus_str_t *s, int refcount);
bool fus_str_detach(struct fus_str_t *s, int refcount, bool free_if_no_refs);

struct fus_str_t *fus_str_create(char *s, bool dup);

char *fus_str_s(struct fus_str_t *s);
int fus_str_len(struct fus_str_t *s);

#endif