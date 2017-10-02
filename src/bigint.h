#ifndef _FUS_BIGINT_H_
#define _FUS_BIGINT_H_


struct fus_bigint_t {
    int refcount;
    int i_len;
    int *i;
};

#endif