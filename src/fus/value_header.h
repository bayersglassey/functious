#ifndef _FUS_VALUE_HEADER_H_
#define _FUS_VALUE_HEADER_H_

struct fus_value_header_t {
    int refcount;
    void *data1;
    void *data2;
};

/* value header */
void fus_value_header_clear_data(struct fus_value_header_t *header);
void fus_value_header_init(struct fus_value_header_t *header);

#endif