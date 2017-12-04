
#include <stdio.h>
#include <string.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "value.h"
#include "nametable.h"
#include "action_info.h"
#include "lib_std.h"


/* lazy... get a real getline(), please */
#define BUFSIZE 200


int fus_lib_std_call(
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    int call_y, struct fus_value_t value_in, struct fus_value_t *value_out
){
    int putline_y = fus_nametable_get_y(nametable, "putline", 7);
    int getline_y = fus_nametable_get_y(nametable, "getline", 7);
    int exit_y = fus_nametable_get_y(nametable, "exit", 4);
    if(call_y == putline_y || call_y == getline_y){
        if(value_in.type != FUS_TYPE_STR){
            fprintf(stderr, "%s: %i: Expected type [s], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
            return 2;
        }
        struct fus_str_t *s = value_in.u.s;
        if(call_y == getline_y){
            char *buffer = malloc(BUFSIZE);
            if(buffer == NULL)return 1;
            printf("%s", nonull_string(s == NULL? NULL: s->s));
            if(fgets(buffer, BUFSIZE, stdin) == NULL)return 1;

            char *newline = strchr(buffer, '\n');
            if(newline != NULL)*newline = '\0';

            struct fus_str_t *s = fus_str_create(buffer, false);
            *value_out = fus_value_str(s);
        }else{
            printf("%s\n", nonull_string(s == NULL? NULL: s->s));
        }
    }else if(call_y == exit_y){
        if(value_in.type != FUS_TYPE_INT){
            fprintf(stderr, "%s: %i: Expected type [i], got [%c]\n", __func__, __LINE__, fus_type_to_c(value_in.type));
            return 2;
        }
        *value_out = value_in;
        fus_value_attach(value_in, 1);
        return 3;
    }else{
        fprintf(stderr, "%s: %i: Unrecognized call sym\n", __func__, __LINE__);
        return 2;
    }
    return 0;
}

