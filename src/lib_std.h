#ifndef _FUS_LIB_STD_H_
#define _FUS_LIB_STD_H_

#include "nametable.h"
#include "action_info.h"

#define FUS_LIB_STD_LIBCODE \
    "($\n" \
    "    [=msg '(`std `putline msg)] =.putline\n" \
    "    [=msg '(`std `getline msg)] =.getline\n" \
    "    [=code '(`std `exit code)] =.exit\n" \
    ")"

int fus_lib_std_call(struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    int call_y, struct fus_value_t value_in, struct fus_value_t *value_out);

#endif