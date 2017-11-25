#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include "nametable.h"
#include "action_info.h"
#include "arr.h"

void fus_fun_code_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *code,
    int code_index,
    const char *txt_open, const char *txt_close,
    int indent, int old_depth, bool is_fusb
);
void fus_fun_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *s, int indent, int depth, bool is_fusb);

#endif