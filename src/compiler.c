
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
#include "compiler.h"


struct fus_compiler_t *fus_compiler_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_compiler_t *compiler = malloc(sizeof(*compiler));
    if(compiler == NULL)return NULL;

    compiler->action_infos = action_infos;
    compiler->nametable = nametable;
    compiler->frame = NULL;

    return compiler;
}

int fus_compiler_push_frame(struct fus_compiler_t *compiler, char type){
    struct fus_compiler_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->type = type;
    new_frame->parent = compiler->frame;
    new_frame->vars = fus_arr_create(0);
    new_frame->upvals = fus_arr_create(0);
    new_frame->stack_size = 0;
    new_frame->code = fus_arr_create(0);

    if(type == '['){
        new_frame->stack_size = 1;
    }

    new_frame->stack_size_min = new_frame->stack_size;
    new_frame->stack_size_max = new_frame->stack_size;

    if(new_frame->vars == NULL || new_frame->upvals == NULL || new_frame->code == NULL){
        free(new_frame->vars);
        free(new_frame->upvals);
        free(new_frame->code);
        free(new_frame);
        return 1;
    }

    fus_arr_attach(new_frame->vars, 1);
    fus_arr_attach(new_frame->upvals, 1);
    fus_arr_attach(new_frame->code, 1);

    compiler->frame = new_frame;
    return 0;
}

void fus_compiler_pop_frame(struct fus_compiler_t *compiler){
    struct fus_compiler_frame_t *old_frame = compiler->frame;
    struct fus_arr_t *code = old_frame->code;

    fus_arr_detach(old_frame->vars, 1);
    fus_arr_detach(old_frame->upvals, 1);
    fus_arr_detach(old_frame->code, 1);
    free(old_frame);

    compiler->frame = old_frame->parent;
}

int fus_compiler_frame_get_var_offset(struct fus_compiler_frame_t *frame){
    int i = 0;
    while(frame->type != '[' && frame->parent != NULL){
        frame = frame->parent;
        i += fus_arr_len(frame->vars);
    }
    return i;
}

int fus_compiler_frame_getvar(struct fus_compiler_frame_t *frame0, int y, int *i_ptr, bool *is_upval_ptr){
    struct fus_compiler_frame_t *frame = frame0;
    while(frame != NULL){
        int n_vars = fus_arr_len(frame->vars);
        for(int i = 0; i < n_vars; i++){
            if(fus_arr_get(frame->vars, i).u.y == y){
                *i_ptr = i + fus_compiler_frame_get_var_offset(frame);
                *is_upval_ptr = false;
                return 0;
            }
        }
        if(frame->type == '['){
            int n_upvals = fus_arr_len(frame->upvals);
            for(int i = 0; i < n_upvals; i++){
                if(fus_arr_get(frame->upvals, i).u.y == y){
                    *i_ptr = i;
                    *is_upval_ptr = true;
                    return 0;
                }
            }

            /* push new upval in the assumption that when we exit [...] the var will be found in surrounding scope */
            RET_IF_NZ(fus_arr_push_r(frame->upvals, fus_value_sym(y)));
            int i = fus_arr_len(frame->upvals) - 1;

            *i_ptr = i;
            *is_upval_ptr = true;
            return 0;
        }
        frame = frame->parent;
    }
    return 2;
}

int fus_compiler_frame_setvar(struct fus_compiler_frame_t *frame0, int y, int *i_ptr){
    struct fus_compiler_frame_t *frame = frame0;
    while(frame != NULL){
        int n_vars = fus_arr_len(frame->vars);
        for(int i = 0; i < n_vars; i++){
            if(fus_arr_get(frame->vars, i).u.y == y){
                *i_ptr = i + fus_compiler_frame_get_var_offset(frame);
                return 0;
            }
        }
        if(frame->type == '[' || frame->type == '(')break;
        frame = frame->parent;
    }
    /* if variable not found, push it in current scope */
    if(frame0->type == '{'){
        fprintf(stderr, "%s: %i: Can't add name in block\n", __func__, __LINE__);
        return 2;
    }
    {
        RET_IF_NZ(fus_arr_push_r(frame0->vars, fus_value_sym(y)));
        /* We've pushed a new var; now figure out its offset */
        int i = fus_arr_len(frame0->vars) - 1;
        *i_ptr = i + fus_compiler_frame_get_var_offset(frame0);
        return 0;
    }
}

void fus_stream_init(struct fus_stream_t *stream){
    stream->row = 0;
    stream->col = 0;
    stream->s = NULL;
}

bool isnamechar(char c){
    return c == '_' || isalpha(c);
}

int fus_compiler_push_action(struct fus_compiler_t *compiler, enum fus_action_e action){
    RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_int(action)));

    struct fus_compiler_frame_t *frame = compiler->frame;
    struct fus_action_info_t *action_info = &compiler->action_infos[action];
    int action_stack_effect = action_info->signature_out_len - action_info->signature_in_len;

    frame->stack_size_min = INT_MIN(
        frame->stack_size_min, frame->stack_size - action_info->signature_in_len);
    frame->stack_size_max = INT_MAX(
        frame->stack_size_max, frame->stack_size - action_info->signature_in_len);
    frame->stack_size += action_stack_effect;
    return 0;
}

int fus_compiler_compile(struct fus_compiler_t *compiler, const char *s){
    struct fus_stream_t stream;
    fus_stream_init(&stream);
    stream.s = s;
    while(1){
        struct fus_token_t token = fus_stream_get_token(&stream);
        if(token.s_len == 0)break;
        // printf("TOKEN: %.*s\n", token.s_len, token.s);
        if(token.s[0] == '#'){
            /* It's a comment, ignore it */
        }else if(token.s_len == 5 && strncmp(token.s, "%void", 5) == 0){
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_void()));
        }else if(token.s_len == 5 && strncmp(token.s, "%true", 5) == 0){
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_bool(true)));
        }else if(token.s_len == 6 && strncmp(token.s, "%false", 6) == 0){
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_bool(false)));
        }else if(token.s[0] == '{'){
            if(token.s_len != 1){
                fprintf(stderr, "%s: %i: Can't parse block\n", __func__, __LINE__);
                return 2;
            }else{
                RET_IF_NZ(fus_compiler_push_frame(compiler, '{'));
            }
        }else if(token.s[0] == '}'){
            if(compiler->frame->parent == NULL || compiler->frame->type != '{'){
                fprintf(stderr, "%s: %i: Can't close block\n", __func__, __LINE__);
                return 2;
            }
            struct fus_value_t value = fus_value_arr(compiler->frame->code);
            fus_compiler_pop_frame(compiler);
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, value));
        }else if(token.s[0] == '('){
            if(token.s_len != 1){
                fprintf(stderr, "%s: %i: Can't parse scope\n", __func__, __LINE__);
                return 2;
            }else{
                RET_IF_NZ(fus_compiler_push_frame(compiler, '('));
            }
        }else if(token.s[0] == ')'){
            if(compiler->frame->parent == NULL || compiler->frame->type != '('){
                fprintf(stderr, "%s: %i: Can't close scope\n", __func__, __LINE__);
                return 2;
            }
            fus_compiler_pop_frame(compiler);
            struct fus_value_t value = fus_value_arr(compiler->frame->code);
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_SCOPE));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, value));
        }else if(token.s[0] == '['){
            if(token.s_len != 1){
                fprintf(stderr, "%s: %i: Can't parse lambda\n", __func__, __LINE__);
                return 2;
            }else{
                RET_IF_NZ(fus_compiler_push_frame(compiler, '['));
            }
        }else if(token.s[0] == ']'){
            if(compiler->frame->parent == NULL || compiler->frame->type != '['){
                fprintf(stderr, "%s: %i: Can't close lambda\n", __func__, __LINE__);
                return 2;
            }else if(compiler->frame->stack_size != 1){
                fprintf(stderr, "%s: %i: Finished lambda with stack size %i (expected: 1)\n", __func__, __LINE__,
                    compiler->frame->stack_size);
                return 2;
            }else if(compiler->frame->stack_size_min < 0){
                fprintf(stderr, "%s: %i: Finished lambda with min stack size %i (expected: >= 0)\n", __func__, __LINE__,
                    compiler->frame->stack_size_min);
                return 2;
            }

            /* Within [...], any failed "compiler_frame_getvar" which made it to the lambda's
            scope and failed were assumed to be upval references, and an upval pushed.
            We now continue that "compiler_frame_getvar" search, possibly "propagating" the
            upval if we hit '[', etc... */
            struct fus_arr_t *upvals = compiler->frame->upvals;
            struct fus_arr_t *vars = compiler->frame->vars;
            int n_template_upvals = fus_arr_len(upvals);
            int n_template_vars = fus_arr_len(vars);
            struct fus_arr_t *template_upvals = fus_arr_create(0);
            for(int j = 0; j < n_template_upvals; j++){
                int y = fus_arr_get(upvals, j).u.y;

                int i;
                bool is_upval;
                int e = fus_compiler_frame_getvar(compiler->frame->parent, y, &i, &is_upval);
                if(e != 0){
                    if(e == 2)fprintf(stderr, "%s: %i: Can't find name\n", __func__, __LINE__);
                    return e;
                }

                RET_IF_NZ(fus_arr_push_r(template_upvals, fus_value_bool(is_upval)));
                RET_IF_NZ(fus_arr_push_r(template_upvals, fus_value_int(i)));
            }

            struct fus_value_t value_code = fus_value_arr(compiler->frame->code);
            fus_compiler_pop_frame(compiler);
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_MKLAMBDA));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_arr(template_upvals)));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_int(n_template_vars)));
            RET_IF_NZ(fus_arr_push_r(compiler->frame->code, value_code));
        }else if(token.s[0] == '"'){
            char *s;
            RET_IF_NZ(parse_str(token.s, token.s_len, &s));
            if(s == NULL){
                fprintf(stderr, "%s: %i: Can't parse str\n", __func__, __LINE__);
                return 2;
            }else{
                struct fus_value_t value = fus_value_str(NULL);
                RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
                RET_IF_NZ(fus_arr_push_r(compiler->frame->code, value));
            }
        }else if(isdigit(token.s[0]) || (token.s_len >= 2 && token.s[0] == '-' && isdigit(token.s[1]))){
            int i;
            if(parse_int(token.s, token.s_len, &i)){
                fprintf(stderr, "%s: %i: Can't parse int\n", __func__, __LINE__);
                return 2;
            }else{
                RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
                RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_int(i)));
            }
        }else if(isnamechar(token.s[0])){
            if(!check_name(token.s, token.s_len)){
                fprintf(stderr, "%s: %i: Can't parse name\n", __func__, __LINE__);
                return 2;
            }else{
                int y = fus_nametable_get_y(compiler->nametable, token.s, token.s_len);
                if(y < 0)return 1;

                int i;
                bool is_upval;
                int e = fus_compiler_frame_getvar(compiler->frame, y, &i, &is_upval);
                if(e != 0){
                    if(e == 2)fprintf(stderr, "%s: %i: Can't find name\n", __func__, __LINE__);
                    return e;
                }

                RET_IF_NZ(fus_compiler_push_action(compiler, is_upval? FUS_ACTION_GETUPVAL: FUS_ACTION_GETVAR));
                RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_int(i)));
            }
        }else if(token.s_len >= 2 && token.s[0] == '=' && isnamechar(token.s[1])){
            if(!check_name(token.s+1, token.s_len-1)){
                fprintf(stderr, "%s: %i: Can't parse name\n", __func__, __LINE__);
                return 2;
            }else{
                int y = fus_nametable_get_y(compiler->nametable, token.s+1, token.s_len-1);
                if(y < 0)return 1;

                int i;
                int e = fus_compiler_frame_setvar(compiler->frame, y, &i);
                if(e != 0){
                    if(e == 2)fprintf(stderr, "%s: %i: Can't find name\n", __func__, __LINE__);
                    return e;
                }

                RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_SETVAR));
                RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_int(i)));
            }
        }else if(token.s_len >= 2 && token.s[0] == '`' && isnamechar(token.s[1])){
            if(!check_name(token.s+1, token.s_len-1)){
                fprintf(stderr, "%s: %i: Can't parse name\n", __func__, __LINE__);
                return 2;
            }else{
                int y = fus_nametable_get_y(compiler->nametable, token.s+1, token.s_len-1);
                if(y < 0)return 1;

                RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
                RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_sym(y)));
            }
        }else{
            bool found = false;
            struct fus_action_info_t action_info;
            int action_info_index;
            int action_info_token_len;
            for(int i = 0; i < FUS_ACTIONS; i++){
                action_info = compiler->action_infos[i];
                action_info_token_len = strlen(action_info.token);

                //printf("CMP: %.*s %s | %i, %i\n", token.s_len, token.s, action_info.token,
                //    action_info.sym_suffixed, token.s[action_info_token_len]);

                if(
                    token.s_len >= action_info_token_len
                    && strncmp(token.s, action_info.token, action_info_token_len) == 0
                ){

                    //printf("CMPD! %c %i\n",
                    //    (action_info.sym_suffixed? 'y': 'n'),
                    //    token.s[action_info_token_len]);

                    if(
                        (action_info.sym_suffixed && isnamechar(token.s[action_info_token_len]))
                        || token.s_len == action_info_token_len
                    ){
                        action_info_index=i;
                        found = true;
                        break;
                    }
                }
            }
            if(!found){
                fprintf(stderr, "%s: %i: Can't parse token\n", __func__, __LINE__);
                return 2;
            }else{
                RET_IF_NZ(fus_compiler_push_action(compiler, action_info_index));
                if(action_info.sym_suffixed){
                    int y = fus_nametable_get_y(compiler->nametable, token.s+action_info_token_len,
                        token.s_len-action_info_token_len);
                    if(y < 0)return 1;
                    RET_IF_NZ(fus_arr_push_r(compiler->frame->code, fus_value_sym(y)));
                }
            }
        }
    }

    return 0;
}


/* LEXING */

struct fus_token_t fus_stream_get_token(struct fus_stream_t *stream){
    struct fus_token_t token;
    const char *code = stream->s;
    int code_len = 0;
    char c;

    // COMMENT_TOKENS == 1: each comment becomes a token
    // COMMENT_TOKENS == 0: comments are thrown away entirely
    #define COMMENT_TOKENS 1

    while(1){

        /* eat whitespace */
        while(c = *code, c != '\0' && isspace(c)){
            if(c == '\n'){
                stream->row++;
                stream->col = 0;
            }else{
                stream->col++;
            }
            code++;
        }

        c = *code;
        #if COMMENT_TOKENS
            /* anything that's not whitespace becomes a token */
            break;
        #else
            /* treat comments like just more whitespace */
            if(c == '#'){
                while(c = *code, c != '\0' && c != '\n'){
                    code++;
                    stream->col++;
                }
            }else{
                break;
            }
        #endif
    }

    c = code[code_len];
    if(c == '\0'){
        // End of string: do nothing.
        // In other words, calling get_token() when the input is empty
        // generates empty tokens of length 0.
    }
    #if COMMENT_TOKENS
        else if(c == '#'){
            while(c = code[code_len], c != '\0' && c != '\n'){
                code_len++;
                stream->col++;
            }
        }
    #endif
    else if(c == '"'){
        /* parse string literal */
        code_len++;
        stream->col++;
        while(1){
            if(code[code_len] == '\\'){
                code_len++;
                stream->col++;
                if(code[code_len] != '\0'){
                    code_len++;
                stream->col++;
                }
                continue;
            }
            if(code[code_len] == '\0')break;
            if(code[code_len] == '"'){
                code_len++;
                stream->col++;
                break;
            }
            code_len++;
            stream->col++;
        }
    }else{
        // close parens can start a token
        if(strchr(")]}", c) != NULL){
            code_len++;
            stream->col++;
        }

        while(1){
            c = code[code_len];
            if(c == '\0')break;
            if(!isgraph(c))break;

            // close parens end a token, and are not included in it
            if(strchr(")]}", c) != NULL)break;

            // open parens are included in token, but also end it
            if(strchr("([{", c) != NULL){
                code_len++;
                stream->col++;
                break;
            }

            code_len++;
            stream->col++;
        }
    }

    stream->s = code + code_len;
    token.s = code;
    token.s_len = code_len;
    return token;
}

int parse_int(const char *code, int code_len, int *i_ptr){
    bool neg = false;
    int n = 0;
    int code_i = 0;
    if(code_len == 0)return 2;

    if(code[0] == '-'){
        neg = true;
        code_i++;
    }

    for(; code_i < code_len; code_i++){
        char c = code[code_i];
        if(!isdigit(c))return 2;
        n = n * 10 + (c - '0');
    }

    if(neg)n = -n;

    *i_ptr = n;
    return 0;
}

bool check_name(const char *code, int code_len){
    int code_i;
    if(code_len == 0)return 1;
    for(code_i = 0; code_i < code_len; code_i++){
        char c = code[code_i];
        if(!(
            c == '_' ||
            isdigit(c) ||
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z')
        ))return false;
    }
    return true;
}

int parse_str(const char *code, int code_len, char **s_ptr){

    /* Check for quotes at start and end, then ignore them */
    if(code_len < 2 || code[code_len-1] != '"'){
        *s_ptr = NULL;
        return 0;
    }else{
        code += 1;
        code_len -= 2;
    }

    char *s0 = malloc(code_len+1);
    if(s0 == NULL)return 1;
    char *s = s0;
    int code_i;
    for(code_i = 0; code_i < code_len; code_i++){
        char c = code[code_i];
        if(c=='\\'){
            code_i++;
            char c2 = code[code_i];
            // We only support \n and \t for now.
            // If we start supporting more stuff, we have to make sure it all gets output properly too.
            if(c2 == 'n')*s = '\n';
            else if(c2 == 't')*s = '\t';
            else *s = c2;
        }else{
            *s = c;
        }
        s++;
    }
    *s = '\0';
    *s_ptr = s0;
    return 0;
}
