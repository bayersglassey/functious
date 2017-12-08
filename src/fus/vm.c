

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "nametable.h"
#include "action_info.h"
#include "compiler.h"
#include "runtime.h"
#include "vm.h"


int fus_vm_init(struct fus_vm_t *vm){
    fus_action_infos_init(vm->action_infos);

    vm->nametable = fus_nametable_create();
    if(vm->nametable == NULL)return 1;

    vm->compiler = fus_compiler_create(vm->action_infos, vm->nametable);
    if(vm->compiler == NULL)return 1;

    vm->runtime = fus_runtime_create(vm->action_infos, vm->nametable);
    if(vm->runtime == NULL)return 1;

    vm->n_syscalls = 0;
    vm->syscalls = NULL;

    RET_IF_NZ(fus_compiler_push_frame(vm->compiler, FUS_COMPILER_FRAME_TYPE_GLOBAL));
    RET_IF_NZ(fus_runtime_push_frame(vm->runtime, FUS_RUNTIME_FRAME_TYPE_GLOBAL, NULL, 0, vm->compiler->frame->code));

    return 0;
}

void fus_vm_cleanup(struct fus_vm_t *vm){
    /* TODO: actually clean up */
}

struct fus_vm_t *fus_vm_create(){
    struct fus_vm_t *vm = malloc(sizeof(*vm));
    if(vm == NULL)return NULL;

    if(fus_vm_init(vm) != 0)return NULL;

    return vm;
}

int fus_vm_reset(struct fus_vm_t *vm){
    fus_vm_cleanup(vm);
    return fus_vm_init(vm);
}


int fus_vm_compile(struct fus_vm_t *vm, const char *line){
    fus_compiler_load(vm->compiler, line);
    while(fus_compiler_is_compiling(vm->compiler)){
        RET_IF_NZ(fus_compiler_compile(vm->compiler));
    }
    return 0;
}
int fus_vm_run(struct fus_vm_t *vm){
    RET_IF_NZ(fus_arr_resize(vm->runtime->frame->vars, fus_arr_len(vm->compiler->frame->vars), true));
    while(fus_runtime_is_running(vm->runtime)){
        RET_IF_NZ(fus_runtime_run(vm->runtime));
    }
    return 0;
}
int fus_vm_exec(struct fus_vm_t *vm, const char *line){
    RET_IF_NZ(fus_vm_compile(vm, line));
    RET_IF_NZ(fus_vm_run(vm));
    return 0;
}
int fus_vm_exec_literal(struct fus_vm_t *vm, struct fus_value_t value){
    RET_IF_NZ(fus_compiler_compile_literal(vm->compiler, value));
    RET_IF_NZ(fus_vm_run(vm));
    return 0;
}



int fus_vm_push_syscall(struct fus_vm_t *vm, fus_syscall *syscall){
    int new_n_syscalls = vm->n_syscalls + 1;

    fus_syscall **new_syscalls = realloc(vm->syscalls, sizeof(*new_syscalls) * new_n_syscalls);
    if(new_syscalls == NULL)return 1;

    int new_syscall_i = new_n_syscalls - 1;
    new_syscalls[new_syscall_i] = syscall;

    vm->n_syscalls = new_n_syscalls;
    vm->syscalls = new_syscalls;

    /* Push the index of the new syscall onto the vm stack, so a registering library can access it in its initial fus code */
    RET_IF_NZ(fus_vm_exec_literal(vm, fus_value_int(new_syscall_i)));
    return 0;
}

