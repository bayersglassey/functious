#ifndef _FUS_STR_H_
#define _FUS_STR_H_

struct fus_str_t {
    int refcount;
    int size;
    int len;
    char *s;
};


#endif