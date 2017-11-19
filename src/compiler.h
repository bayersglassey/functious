#ifndef _FUS_COMPILER_H_
#define _FUS_COMPILER_H_

#include <stdbool.h>

#include "nametable.h"
#include "action_info.h"

struct fus_stream_t {
    int row;
    int col;
    const char *s;
};

struct fus_token_t {
    const char *s;
    int s_len;
};

struct fus_compiler_t {
    struct fus_nametable_t *nametable;
    struct fus_action_info_t *action_infos;
    struct fus_compiler_frame_t *frame;
};

struct fus_compiler_frame_t {
    char type;
    struct fus_compiler_frame_t *parent;
    struct fus_arr_t *vars;
    struct fus_arr_t *upvals;
    int stack_size;
    int stack_size_min;
    int stack_size_max;
    struct fus_arr_t *code;
};


struct fus_compiler_t *fus_compiler_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable);
int fus_compiler_push_frame(struct fus_compiler_t *compiler, char type);
void fus_compiler_pop_frame(struct fus_compiler_t *compiler);
int fus_compiler_compile(struct fus_compiler_t *compiler, const char *s);

struct fus_token_t fus_stream_get_token(struct fus_stream_t *stream);
int parse_str(const char *code, int code_len, char **s_ptr);
bool check_name(const char *code, int code_len);
int parse_int(const char *code, int code_len, int *i_ptr);

#endif