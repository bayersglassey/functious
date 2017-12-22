
#include <stdlib.h>
#include "value_header.h"

void fus_value_header_clear_data(struct fus_value_header_t *header){
    header->data1 = NULL;
    header->data2 = NULL;
}

void fus_value_header_init(struct fus_value_header_t *header){
    header->refcount = 0;
    fus_value_header_clear_data(header);
}

