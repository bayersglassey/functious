#ifndef _FUS_SYSCALL_H_
#define _FUS_SYSCALL_H_

#include "nametable.h"
#include "action_info.h"


typedef int fus_syscall(struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    struct fus_value_t value_in, struct fus_value_t *value_out);

#endif