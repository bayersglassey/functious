
#include "builtin.h"

const char *fus_builtin_names[FUS_BUILTINS] = FUS_BUILTIN_NAMES;

const char *fus_builtin_get_name(enum fus_builtin_e n){
    if(n < 0 || n >= FUS_BUILTINS)return "<UNKNOWN BUILTIN>";
    return fus_builtin_names[n];
}
