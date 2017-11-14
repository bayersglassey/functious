#ifndef _FUS_STR_H_
#define _FUS_STR_H_

struct fus_str_t {
    int refcount;
    int size;
    int len;
    char *s;
};


void fus_str_init(struct fus_str_t *s);
void fus_str_cleanup(struct fus_str_t *s);
void fus_str_attach(struct fus_str_t *s, int refcount);
bool fus_str_detach(struct fus_str_t *s, int refcount);
int fus_str_alloc(struct fus_str_t **s_ptr);


#endif