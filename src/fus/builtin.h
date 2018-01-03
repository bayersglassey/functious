#ifndef _FUS_BUILTIN_H_
#define _FUS_BUILTIN_H_


enum fus_builtin_e {
    FUS_BUILTIN_VOID,
    FUS_BUILTIN_OBJ, FUS_BUILTIN_CODE, FUS_BUILTIN_FUN, FUS_BUILTIN_ERR,

    FUS_BUILTIN_ERR_EMPTY,

    FUS_BUILTINS
};

const char *fus_builtin_get_name(enum fus_builtin_e n);

#endif