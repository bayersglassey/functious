#ifndef _FUS_SIGNATURE_H_
#define _FUS_SIGNATURE_H_

#include <stdio.h>


struct fus_signature_t {
    int len;
    char *s;
};


void fus_signature_init(struct fus_signature_t *signature);
void fus_signature_cleanup(struct fus_signature_t *signature);
void fus_signature_print(struct fus_signature_t *signature, FILE *file);


#endif
