#ifndef _FUS_ACTION_H_
#define _FUS_ACTION_H_

#include <stdio.h>
#include <stdbool.h>

#include "action_enum.h"
#include "runtime.h"
#include "value.h"

struct fus_value_t;

struct fus_runtime_t;
typedef int fus_action_callback_f(struct fus_runtime_t *runtime, struct fus_value_t *ins, struct fus_value_t *outs, struct fus_value_t *args);


struct fus_action_info_t {
    const char *name;
    const char *token;
    bool sym_suffixed;
    int signature_in_len;
    const char *signature_in;
    int signature_out_len;
    const char *signature_out;
    int n_args;
    fus_action_callback_f *callback;
};


void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]);
void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info);
struct fus_action_info_t *fus_action_get_infos();
struct fus_action_info_t *fus_action_get_info(enum fus_action_e x);
int fus_action_find(const char *s, int s_len);
const char *fus_action_get_name(enum fus_action_e x);

#endif