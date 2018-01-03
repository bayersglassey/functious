
#include <string.h>

#include "builtin.h"

const char *fus_builtin_names[FUS_BUILTINS] = FUS_BUILTIN_NAMES;

int fus_builtin_find(const char *s, int s_len){
    for(int i = 0; i < FUS_BUILTINS; i++){
        const char *name = fus_builtin_names[i];
        int name_len = strlen(name);
        if(s_len == name_len && strncmp(s, name, name_len) == 0){
            return i;
        }
    }
    return -1;
}

const char *fus_builtin_get_name(enum fus_builtin_e n){
    if(n < 0 || n >= FUS_BUILTINS)return "<UNKNOWN BUILTIN>";
    return fus_builtin_names[n];
}
