
#include <stdio.h>
#include <string.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "value.h"
#include "nametable.h"
#include "action_info.h"
#include "lib_io.h"


/* lazy... get a real getline(), please */
#define BUFSIZE 200


int fus_lib_io_register(struct fus_vm_t *vm){
    RET_IF_NZ(fus_vm_push_syscall(vm, &fus_lib_io_getline));
    RET_IF_NZ(fus_vm_push_syscall(vm, &fus_lib_io_putline));
    RET_IF_NZ(fus_vm_push_syscall(vm, &fus_lib_io_exit));
    RET_IF_NZ(fus_vm_exec(vm,
        "($\n"
        "  [=msg '(0 msg)] =.getline\n"
        "  [=msg '(1 msg)] =.putline\n"
        "  [=code '(2 code)] =.exit\n"
        ")"
    ));
    /*
    RET_IF_NZ(fus_vm_exec(vm,
        "(=getline =putline =exit $\n"
        "  [=msg '(getline msg)] =.getline\n"
        "  [=msg '(putline msg)] =.putline\n"
        "  [=code '(exit code)] =.exit\n"
        ")"
    ));
    */
    return 0;
}


int fus_lib_io_putline(
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    struct fus_value_t value_in, struct fus_value_t *value_out
){
    if(value_in.type != FUS_TYPE_STR){
        fprintf(stderr, "%s: %i: Expected type [s], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
        return 2;
    }
    struct fus_str_t *s = value_in.u.s;
    printf("%s\n", nonull_string(s == NULL? NULL: s->s));
    return 0;
}

int fus_lib_io_getline(
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    struct fus_value_t value_in, struct fus_value_t *value_out
){
    if(value_in.type != FUS_TYPE_STR){
        fprintf(stderr, "%s: %i: Expected type [s], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
        return 2;
    }
    struct fus_str_t *s = value_in.u.s;

    char *buffer = malloc(BUFSIZE);
    if(buffer == NULL)return 1;
    printf("%s", nonull_string(s == NULL? NULL: s->s));
    if(fgets(buffer, BUFSIZE, stdin) == NULL)return 1;

    char *newline = strchr(buffer, '\n');
    if(newline != NULL)*newline = '\0';

    struct fus_str_t *ss = fus_str_create(buffer, false);
    *value_out = fus_value_str(ss);
    return 0;
}


int fus_lib_io_exit(
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    struct fus_value_t value_in, struct fus_value_t *value_out
){
    if(value_in.type != FUS_TYPE_INT){
        fprintf(stderr, "%s: %i: Expected type [i], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
        return 2;
    }
    *value_out = value_in;
    fus_value_attach(value_in, 1);
    return 3;
}

