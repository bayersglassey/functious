#ifndef _FUS_VM_H_
#define _FUS_VM_H_

#include "nametable.h"
#include "action_info.h"
#include "compiler.h"
#include "runtime.h"

struct fus_vm_t {
    struct fus_nametable_t *nametable;
    struct fus_action_info_t action_infos[FUS_ACTIONS];
    struct fus_compiler_t *compiler;
    struct fus_runtime_t *runtime;
};

struct fus_vm_t *fus_vm_create();
int fus_vm_reset(struct fus_vm_t *vm);
int fus_vm_exec(struct fus_vm_t *vm, const char *line);

#endif