
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "util/util.h"
#include "nametable.h"
#include "action.h"
#include "value.h"
#include "arr.h"
#include "obj.h"
//#include "fun.h"
#include "serializer.h"

#define SERIALIZER_ERR_INFO(serializer) ERR_INFO(); fus_serializer_print_lineinfo(stderr, serializer)

struct fus_serializer_t *fus_serializer_create(struct fus_nametable_t *nametable){
    struct fus_serializer_t *serializer = malloc(sizeof(*serializer));
    if(serializer == NULL)return NULL;

    fus_stream_init(&serializer->stream, NULL);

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

    if(type == FUS_SERIALIZER_FRAME_TYPE_OBJ)new_frame->values->label = FUS_BUILTIN_OBJ;
    else if(type == FUS_SERIALIZER_FRAME_TYPE_CODE)new_frame->values->label = FUS_BUILTIN_CODE;
    else if(type == FUS_SERIALIZER_FRAME_TYPE_FUN)new_frame->values->label = FUS_BUILTIN_CODE;

    new_frame->vars = fus_obj_create();
    if(new_frame->vars == NULL)return 1;
    fus_arr_attach(new_frame->vars, 1);

    serializer->frame = new_frame;
    return 0;
}

int fus_serializer_pop_frame(struct fus_serializer_t *serializer, struct fus_value_t *value_ptr){
    struct fus_serializer_frame_t *frame = serializer->frame;
    struct fus_arr_t *values = frame->values;

    serializer->frame = frame->parent;

    if(value_ptr != NULL){
        switch(frame->type){
            case FUS_SERIALIZER_FRAME_TYPE_PAREN: {
                int n_values = fus_arr_len(values);
                if(n_values != 1){
                    SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Paren with %i values (should be 1)\n", n_values);
                    return 2;
                }
                *value_ptr = fus_arr_get_first(values);
                break;
            }
            case FUS_SERIALIZER_FRAME_TYPE_ARR: *value_ptr = fus_value_arr(values); break;
            case FUS_SERIALIZER_FRAME_TYPE_OBJ: {
                int n_values = fus_arr_len(values);
                if(n_values % 2 != 0){
                    SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Obj with %i values (should be multiple of 2)\n", n_values);
                    return 2;
                }
                for(int i = 0; i < n_values; i += 2){
                    int type = fus_arr_get(values, i).type;
                    if(type != FUS_TYPE_SYM){
                        SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Obj value %i not sym: %c\n", i, fus_type_to_c(type));
                        return 2;
                    }
                }
                *value_ptr = fus_value_arr(values);
                break;
            }
            case FUS_SERIALIZER_FRAME_TYPE_CODE: *value_ptr = fus_value_arr(values); break;
            case FUS_SERIALIZER_FRAME_TYPE_FUN: {
                /*
                struct fus_arr_t *f = fus_fun_create(values);
                if(f == NULL)return 1;
                *value_ptr = fus_value_arr(f);
                */
                *value_ptr = fus_value_arr(values);
                break;
            }
            default: {
                SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Unrecognized frame type: %i\n", frame->type);
                return 2;
            }
        }
        fus_arr_detach(frame->values, 1, false);
    } else fus_arr_detach(frame->values, 1, true);

    fus_arr_detach(frame->vars, 1, true);

    return 0;
}

int fus_serializer_push_value(struct fus_serializer_t *serializer, struct fus_value_t value){
    struct fus_serializer_frame_t *frame = serializer->frame;
    RET_IF_NZ(fus_arr_push_r(frame->values, value));
    return 0;
}

void fus_serializer_print_lineinfo(FILE *f, struct fus_serializer_t *serializer){
    struct fus_stream_t *stream = &serializer->stream;
    fprintf(f, "row=%i, col=%i: ", stream->row+1, stream->col+1);
}

int fus_serializer_get_var(struct fus_serializer_t *serializer, int y, struct fus_value_t *value_ptr){
    struct fus_serializer_frame_t *frame = serializer->frame;
    while(frame != NULL){
        if(fus_obj_get_sym(frame->vars, NULL, y, value_ptr) == 0){
            return 0;
        }
        frame = frame->parent;
    }
    SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Could not find name %i\n", y);
    return 2;
}




bool fus_serializer_is_empty(struct fus_serializer_t *serializer){
    return serializer->stream.is_empty;
}

void fus_serializer_load(struct fus_serializer_t *serializer, const char *s){
    fus_stream_init(&serializer->stream, s);
}

int fus_serializer_serialize(struct fus_serializer_t *serializer){
    while(1){
        struct fus_token_t token = fus_stream_get_token(&serializer->stream);
        if(token.s_len == 0)return 0;

        if(serializer->debug_print_step){
            printf("\n");
            printf("SERIALIZING TOKEN: %.*s\n", token.s_len, token.s);
        }

        RET_IF_NZ(fus_serializer_serialize_step(serializer, token));

        if(serializer->debug_print_step){
            printf("DONE SERIALIZING TOKEN\n");
        }
    }
    return 0;
}

int fus_serializer_serialize_step(struct fus_serializer_t *serializer, struct fus_token_t token){
    if(serializer->frame == NULL){
        SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "No serializer frame\n");
        return 2;
    }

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
        if(
            serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_PAREN ||
            serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_ARR ||
            serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_OBJ
        ){
            struct fus_value_t value;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
            RET_IF_NZ(fus_serializer_push_value(serializer, value));
        }else{
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Wrong closing symbol: '%.*s'\n", token.s_len, token.s);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '['){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_FUN));
    }else if(token.s_len == 1 && token.s[0] == ']'){
        if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_FUN){
            struct fus_value_t value;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
            RET_IF_NZ(fus_serializer_push_value(serializer, value));
        }else{
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Wrong closing symbol: '%.*s'\n", token.s_len, token.s);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '{'){
        RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_CODE));
    }else if(token.s_len == 1 && token.s[0] == '}'){
        if(serializer->frame->type == FUS_SERIALIZER_FRAME_TYPE_CODE){
            struct fus_value_t value;
            RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
            RET_IF_NZ(fus_serializer_push_value(serializer, value));
        }else{
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Wrong closing symbol: '%.*s'\n", token.s_len, token.s);
            return 2;
        }
    }else if(token.s[0] == '"'){
        char *s;
        RET_IF_NZ(parse_str(token.s, token.s_len, &s));
        if(s == NULL){
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse str: %.*s\n", token.s_len, token.s);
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
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse int: %.*s\n", token.s_len, token.s);
            return 2;
        }else{
            RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_int(i)));
        }
    }else if(token.s_len >= 2 && token.s[0] == '`' && isnamechar(token.s[1])){
        if(!check_name(token.s+1, token.s_len-1)){
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse name: %.*s\n", token.s_len, token.s);
            return 2;
        }
        int y = fus_nametable_get_y(serializer->nametable, token.s+1, token.s_len-1);
        if(y < 0)return 1;

        RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_sym(y)));
    }else if(token.s_len >= 2 && token.s[0] == '%'){
        if(token.s_len >= 3 && token.s[token.s_len-1] == '('){
            int i = fus_builtin_find(token.s+1, token.s_len-2);
            if(i < 0){
                SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse builtin: %.*s\n", token.s_len-1, token.s);
                return 2;
            }
            RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_ARR));
            serializer->frame->values->label = i;
        }else{
            int i;
            if(i = fus_builtin_find(token.s+1, token.s_len-1), i >= 0){
                RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_builtin(i)));
            }else if(i = fus_action_find(token.s+1, token.s_len-1), i >= 0){
                RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_action(i)));
            }else if(i = fus_type_find(token.s+1, token.s_len-1), i >= 0){
                RET_IF_NZ(fus_serializer_push_value(serializer, fus_value_type(i)));
            }else{
                SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse builtin/action/type: %.*s\n", token.s_len, token.s);
                return 2;
            }
        }
    }else if(token.s_len >= 2 && token.s[0] == '=' && isnamechar(token.s[1])){
        if(!check_name(token.s + 1, token.s_len - 1)){
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse name: %.*s\n", token.s_len - 1, token.s + 1);
            return 2;
        }else{
            int y = fus_nametable_get_y(serializer->nametable, token.s + 1, token.s_len - 1);
            if(y < 0)return 1;

            struct fus_arr_t *values = serializer->frame->values;
            struct fus_arr_t *vars = serializer->frame->vars;

            struct fus_value_t value;
            RET_IF_NZ(fus_arr_pop_r(values, &value));
            RET_IF_NZ(fus_obj_set_sym(vars, NULL, y, value));
        }
    }else if(isnamechar(token.s[0])){
        if(!check_name(token.s, token.s_len)){
            SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse name: %.*s\n", token.s_len, token.s);
            return 2;
        }else{
            int y = fus_nametable_get_y(serializer->nametable, token.s, token.s_len);
            if(y < 0)return 1;

            struct fus_value_t value;
            RET_IF_NZ(fus_serializer_get_var(serializer, y, &value));

            struct fus_arr_t *values = serializer->frame->values;
            RET_IF_NZ(fus_arr_push_r(values, value));
        }
    }else{
        SERIALIZER_ERR_INFO(serializer); fprintf(stderr, "Can't parse token: %.*s\n", token.s_len, token.s);
        return 2;
    }
    return 0;
}

int fus_serializer_argparse(int frame_type, int n_args, char *args[], struct fus_serializer_t **serializer_ptr){

    struct fus_nametable_t *nametable = fus_nametable_create();
    if(nametable == NULL)return 1;

    struct fus_serializer_t *serializer = *serializer_ptr = fus_serializer_create(nametable);
    if(serializer == NULL)return 1;

    RET_IF_NZ(fus_serializer_push_frame(serializer, frame_type));

    for(int i = 1; i < n_args; i++){
        if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *s = load_file(filename);
            if(s == NULL)return 1;
            fus_serializer_load(serializer, s);
            RET_IF_NZ(fus_serializer_serialize(serializer));
            free(s);
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *s = args[i];
            fus_serializer_load(serializer, s);
            RET_IF_NZ(fus_serializer_serialize(serializer));
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }

    if(serializer->frame->parent != NULL){
        ERR_INFO(); fprintf(stderr, "Unclosed block\n"); return 2;
        return 2;
    }

    return 0;
}

