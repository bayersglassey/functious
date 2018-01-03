
#include <string.h>

#include "type.h"

const char *fus_type_names[FUS_TYPES] = FUS_TYPE_NAMES;

int index_of(const char *s, char c){
    char *s2 = strchr(s, c);
    if(s2 == NULL)return -1;
    return s2 - s;
}

enum fus_type_e fus_type_from_c(char c){
    return index_of(FUS_TYPE_SIGNATURE, c);
}

int fus_type_to_c(enum fus_type_e type){
    if(type < 0 || type >= FUS_TYPES)return '!';
    return FUS_TYPE_SIGNATURE[type];
}

int fus_type_find(const char *s, int s_len){
    for(int i = 0; i < FUS_TYPES; i++){
        const char *name = fus_type_names[i];
        int name_len = strlen(name);
        if(s_len == name_len && strncmp(s, name, name_len) == 0){
            return i;
        }
    }
    return -1;
}

const char *fus_type_get_name(enum fus_type_e t){
    if(t < 0 || t >= FUS_TYPES)return "<UNKNOWN TYPE>";
    return fus_type_names[t];
}
