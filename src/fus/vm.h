#ifndef _FUS_VM_H_
#define _FUS_VM_H_

#include "nametable.h"
#include "action_info.h"
#include "syscall.h"
#include "compiler.h"
#include "runtime.h"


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
int fus_vm_exec_literal(struct fus_vm_t *vm, struct fus_value_t value);

int fus_vm_push_syscall(struct fus_vm_t *vm, fus_syscall *syscall);

#endif