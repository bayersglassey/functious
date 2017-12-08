#ifndef _FUS_LIB_IO_H_
#define _FUS_LIB_IO_H_

#include "nametable.h"
#include "action_info.h"
#include "syscall.h"
#include "vm.h"

int fus_lib_io_register(struct fus_vm_t *vm);

fus_syscall fus_lib_io_getline;
fus_syscall fus_lib_io_putline;
fus_syscall fus_lib_io_exit;

#endif