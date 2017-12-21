
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "util/util.h"
#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "arr.h"
#include "obj.h"
#include "serializer.h"


struct fus_serializer_t *fus_serializer_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_serializer_t *serializer = malloc(sizeof(*serializer));
    if(serializer == NULL)return NULL;

    fus_stream_init(&serializer->stream, NULL);
    fus_token_init(&serializer->token);

    serializer->action_infos = action_infos;
    serializer->nametable = nametable;
    serializer->frame = NULL;

    serializer->debug_print_step = false;

    return serializer;
}

int fus_serializer_push_frame(struct fus_serializer_t *serializer, int type){
    struct fus_serializer_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->type = type;
    new_frame->parent = serializer->frame;

    new_frame->values = fus_arr_create(0);
    if(new_frame->values == NULL)return 1;

    fus_arr_attach(new_frame->values, 1);

    serializer->frame = new_frame;
    return 0;
}

int fus_serializer_pop_frame(struct fus_serializer_t *serializer, struct fus_arr_t **values_ptr){
    struct fus_serializer_frame_t *old_frame = serializer->frame;
    struct fus_arr_t *values = old_frame->values;

    serializer->frame = old_frame->parent;

    if(values_ptr != NULL){
        *values_ptr = old_frame->values;
        fus_arr_detach(old_frame->values, 1, false);
    } else fus_arr_detach(old_frame->values, 1, true);
    free(old_frame);

    return 0;
}

int fus_serializer_push_value(struct fus_serializer_t *serializer, struct fus_value_t value){
    struct fus_serializer_frame_t *frame = serializer->frame;
    RET_IF_NZ(fus_arr_push_r(frame->values, value));
    return 0;
}




bool fus_serializer_is_empty(struct fus_serializer_t *serializer){
    return serializer->stream.is_empty;
}

void fus_serializer_load(struct fus_serializer_t *serializer, const char *s){
    fus_stream_init(&serializer->stream, s);
    fus_token_init(&serializer->token);
}

int fus_serializer_serialize(struct fus_serializer_t *serializer){
    while(1){
        serializer->token = fus_stream_get_token(&serializer->stream);
        if(serializer->token.s_len == 0)return 0;

        if(serializer->debug_print_step){
            printf("\n");
            printf("SERIALIZING TOKEN: %.*s\n", serializer->token.s_len, serializer->token.s);
        }

        RET_IF_NZ(fus_serializer_serialize_step(serializer));

        if(serializer->debug_print_step){
            printf("DONE SERIALIZING TOKEN\n");
        }
    }
    return 0;
}

int fus_serializer_serialize_step(struct fus_serializer_t *serializer){
    struct fus_token_t token = serializer->token;
    if(token.s[0] == '#'){
        /* It's a comment, ignore it */
    }else if(token.s_len == 5 && strncmp(token.s, "%void", 5) == 0){
        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_void()));
    }else if(token.s_len == 5 && strncmp(token.s, "%true", 5) == 0){
        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_bool(true)));
    }else if(token.s_len == 6 && strncmp(token.s, "%false", 6) == 0){
        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_bool(false)));
    }else if(token.s_len == 1 && token.s[0] == '('){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_PAREN));
    }else if(token.s_len == 2 && strncmp(token.s, "'(", 2) == 0){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_ARR));
    }else if(token.s_len == 2 && strncmp(token.s, "$(", 2) == 0){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_OBJ));
    }else if(token.s_len == 1 && token.s[0] == ')'){
        if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_PAREN){
            struct fus_arr_t *values;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &values));
            int values_len = fus_arr_len(values);
            if(values_len != 1){
                fprintf(stderr, "%s: %i: Paren expects 1 value, got %i\n", __func__, __LINE__, values_len);
                return 2;
            }
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_arr_get_first(values)));
        }else if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_ARR){
            struct fus_arr_t *values;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &values));
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_arr(values)));
        }else if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_OBJ){
            struct fus_arr_t *values;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &values));
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_obj(values)));
        }else{
            fprintf(stderr, "%s: %i: Can't close paren\n", __func__, __LINE__);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '['){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_FUN));
    }else if(token.s_len == 1 && token.s[0] == ']'){
        if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_FUN){
            struct fus_arr_t *values;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &values));
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_fun(values)));
        }else{
            fprintf(stderr, "%s: %i: Can't close lambda\n", __func__, __LINE__);
            return 2;
        }
    }else if(token.s[0] == '"'){
        char *s;
        RET_IF_NZ(parse_str(token.s, token.s_len, &s));
        if(s == NULL){
            fprintf(stderr, "%s: %i: Can't parse str: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            struct fus_str_t *ss = fus_str_create(s, true);
            if(ss == NULL)return 1;
            struct fus_value_t value = fus_value_str(ss);
            RET_IF_NZ(fus_serializer_push_value(serializer, value));
        }
    }else if(isdigit(token.s[0]) || (token.s_len >= 2 && (token.s[0] == '-' || token.s[0] == '+') && isdigit(token.s[1]))){
        int i;
        if(parse_int(token.s, token.s_len, &i)){
            fprintf(stderr, "%s: %i: Can't parse int: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_int(i)));
        }
    }else if(token.s_len >= 2 && token.s[0] == '`' && isnamechar(token.s[1])){
        if(!check_name(token.s+1, token.s_len-1)){
            fprintf(stderr, "%s: %i: Can't parse name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }
        int y = fus_nametable_get_y(serializer->nametable, token.s+1, token.s_len-1);
        if(y < 0)return 1;

        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_sym(y)));
    }else if(token.s_len >= 2 && token.s[0] == '%'){

        int action_info_index = -1;
        for(int i = 0; i < FUS_ACTIONS; i++){
            struct fus_action_info_t action_info = serializer->action_infos[i];
            int action_info_name_len = strlen(action_info.name);
            if(
                token.s_len == action_info_name_len + 1 &&
                strncmp(token.s + 1, action_info.name, action_info_name_len) == 0
            ){
                action_info_index = i;
                break;
            }
        }

        if(action_info_index == -1){
            fprintf(stderr, "%s: %i: Can't parse action: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }

        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_action(action_info_index)));
    }else if(isnamechar(token.s[0])){
        bool is_assign = token.s[token.s_len - 1] == '=';
        int name_len = is_assign? token.s_len - 1: token.s_len;
        if(!check_name(token.s, name_len)){
            fprintf(stderr, "%s: %i: Can't parse name: %.*s\n", __func__, __LINE__, name_len, token.s);
            return 2;
        }else{
            int y = fus_nametable_get_y(serializer->nametable, token.s, token.s_len);
            if(y < 0)return 1;

            fprintf(stderr, "%s: %i: IMPLEMENT VARIABLES PLZ\n", __func__, __LINE__);
            return 2;
        }
    }else{
        fprintf(stderr, "%s: %i: Can't parse token: %.*s\n", __func__, __LINE__, token.s_len, token.s);
        return 2;
    }
    return 0;
}


