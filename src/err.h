#ifndef _FUS_ERR_H_
#define _FUS_ERR_H_

#include "T.h"


struct fus_err_t {
    int refcount;
};


DECLARE_FUS_ATTACH(err)
DECLARE_FUS_DETACH(err)


void fus_err_init(struct fus_err_t *e);
void fus_err_cleanup(struct fus_err_t *e);


#endif