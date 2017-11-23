#ifndef _FUS_FUN_H_
#define _FUS_FUN_H_

#include "nametable.h"
#include "action_info.h"
#include "arr.h"

void fus_fun_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *s, int indent, int depth, bool is_fusb);

#endif