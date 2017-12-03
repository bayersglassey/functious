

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


int fus_vm_exec(struct fus_vm_t *vm, const char *line){
    fus_compiler_load(vm->compiler, line);
    while(fus_compiler_is_compiling(vm->compiler)){
        RET_IF_NZ(fus_compiler_compile(vm->compiler));
    }
    RET_IF_NZ(fus_arr_resize(vm->runtime->frame->vars, fus_arr_len(vm->compiler->frame->vars), true));
    while(fus_runtime_is_running(vm->runtime)){
        RET_IF_NZ(fus_runtime_run(vm->runtime));
    }
    return 0;
}
