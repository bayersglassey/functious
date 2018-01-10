#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_


#include "fus/nametable.h"
#include "fus/value.h"

struct fus_value_t;


enum fus_fun_field_e {
    /* stack index: start of stack space used by current code "frame".
    The "return" data is stored on the stack, directly before the stack index. */
    FUN_FIELD_STACK,
    FUN_FIELD_STACK_INDEX,

    /* code index: index of next action to execute */
    FUN_FIELD_CODE,
    FUN_FIELD_CODE_INDEX,

    FUN_FIELDS
};

enum fus_fun_frame_field_e {
    /* shape of data stored on the stack, used to "return" from local calls */

    FUN_FRAME_FIELD_STACK_INDEX,

    FUN_FRAME_FIELD_CODE,
    FUN_FRAME_FIELD_CODE_INDEX,

    FUN_FRAME_FIELDS
};


struct fus_arr_t *create_fun(struct fus_arr_t *code);

int step(struct fus_arr_t *fun, struct fus_nametable_t *nametable);

#endif