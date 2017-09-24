#ifndef _FUS_BIGINT_H_
#define _FUS_BIGINT_H_

#include "T.h"

struct fus_bigint_t {
    int refcount;
    int i_len;
    int *i;
};


DECLARE_FUS_ATTACH(bigint)
DECLARE_FUS_DETACH(bigint)


#endif