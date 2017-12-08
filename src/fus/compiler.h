#ifndef _FUS_COMPILER_H_
#define _FUS_COMPILER_H_

#include <stdbool.h>

#include "nametable.h"
#include "action_info.h"
#include "lexer.h"


#define FUS_COMPILER_FRAME_TYPE_GLOBAL     0
#define FUS_COMPILER_FRAME_TYPE_SCOPE      1
#define FUS_COMPILER_FRAME_TYPE_MKLAMBDA   2
#define FUS_COMPILER_FRAME_TYPE_MKARR      3
#define FUS_COMPILER_FRAME_TYPE_THEN       4
#define FUS_COMPILER_FRAME_TYPE_ELSE       5
#define FUS_COMPILER_FRAME_TYPE_CALL       6

struct fus_compiler_t {
    struct fus_stream_t stream;
    struct fus_token_t token;
    struct fus_nametable_t *nametable;
    struct fus_action_info_t *action_infos;
    struct fus_compiler_frame_t *frame;
    bool debug_print_step;
};

struct fus_compiler_frame_t {
    int type;
    struct fus_compiler_frame_t *parent;
    struct fus_arr_t *vars;
    struct fus_arr_t *upvals;
    int stack_size;
    struct fus_arr_t *code;
};


struct fus_compiler_t *fus_compiler_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable);
int fus_compiler_push_frame(struct fus_compiler_t *compiler, int type);
int fus_compiler_pop_frame(struct fus_compiler_t *compiler, struct fus_arr_t **code_ptr);

int fus_compiler_push_action(struct fus_compiler_t *compiler, enum fus_action_e action);
int fus_compiler_push_value(struct fus_compiler_t *compiler, struct fus_value_t value);

bool fus_compiler_is_compiling(struct fus_compiler_t *compiler);
void fus_compiler_load(struct fus_compiler_t *compiler, const char *s);
int fus_compiler_compile(struct fus_compiler_t *compiler);
int fus_compiler_compile_literal(struct fus_compiler_t *compiler, struct fus_value_t value);
int fus_compiler_compile_step(struct fus_compiler_t *compiler);

#endif