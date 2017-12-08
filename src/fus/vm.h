#ifndef _FUS_VM_H_
#define _FUS_VM_H_

#include "nametable.h"
#include "action_info.h"
#include "compiler.h"
#include "runtime.h"


typedef int fus_syscall(struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    int call_y, struct fus_value_t value_in, struct fus_value_t *value_out);


struct fus_vm_t {
    struct fus_nametable_t *nametable;
    struct fus_action_info_t action_infos[FUS_ACTIONS];
    struct fus_compiler_t *compiler;
    struct fus_runtime_t *runtime;

    int n_syscalls;
    fus_syscall **syscalls;
};

struct fus_vm_t *fus_vm_create();
void fus_vm_cleanup(struct fus_vm_t *vm);
int fus_vm_reset(struct fus_vm_t *vm);
int fus_vm_exec(struct fus_vm_t *vm, const char *line);

int fus_vm_push_syscall(struct fus_vm_t *vm, fus_syscall *syscall, int *i_ptr);

#endif