#ifndef _FUS_SERIALIZER_H_
#define _FUS_SERIALIZER_H_

#include <stdbool.h>

#include "nametable.h"
#include "action_info.h"
#include "lexer.h"


#define FUS_SERIALIZER_FRAME_TYPE_PAREN      0
#define FUS_SERIALIZER_FRAME_TYPE_ARR        1
#define FUS_SERIALIZER_FRAME_TYPE_OBJ        2
#define FUS_SERIALIZER_FRAME_TYPE_CODE       3
#define FUS_SERIALIZER_FRAME_TYPE_FUN        4

struct fus_serializer_t {
    struct fus_stream_t stream;
    struct fus_nametable_t *nametable;
    struct fus_action_info_t *action_infos;
    struct fus_serializer_frame_t *frame;
    bool debug_print_step;
};

struct fus_serializer_frame_t {
    int type;
    struct fus_serializer_frame_t *parent;
    struct fus_arr_t *values;
    struct fus_arr_t *vars;
};


struct fus_serializer_t *fus_serializer_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable);
int fus_serializer_push_frame(struct fus_serializer_t *serializer, int type);
int fus_serializer_pop_frame(struct fus_serializer_t *serializer, struct fus_value_t *value_ptr);

int fus_serializer_push_value(struct fus_serializer_t *serializer, struct fus_value_t value);
void fus_serializer_print_lineinfo(FILE *f, struct fus_serializer_t *serializer);

bool fus_serializer_is_empty(struct fus_serializer_t *serializer);
void fus_serializer_load(struct fus_serializer_t *serializer, const char *s);
int fus_serializer_serialize(struct fus_serializer_t *serializer);
int fus_serializer_serialize_step(struct fus_serializer_t *serializer, struct fus_token_t token);
int fus_serializer_argparse(int frame_type, int n_args, char *args[], struct fus_serializer_t **serializer_ptr);

#endif