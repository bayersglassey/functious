#ifndef _FUS_STR_H_
#define _FUS_STR_H_

#include "T.h"


struct fus_str_t {
    int refcount;
    int size;
    int len;
    char *s;
};



DECLARE_FUS_ATTACH(str)
DECLARE_FUS_DETACH(str)


void fus_str_init(struct fus_str_t *s);
void fus_str_cleanup(struct fus_str_t *s);


#endif