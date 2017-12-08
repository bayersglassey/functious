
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


int fus_compiler_frame_initial_stack_size(int type){
    return type == FUS_COMPILER_FRAME_TYPE_MKLAMBDA? 1: 0;
}
bool fus_compiler_frame_is_root_scope(int type){
    /* A root scope is one which will correspond to a runtime frame. */
    return type == FUS_COMPILER_FRAME_TYPE_GLOBAL || type == FUS_COMPILER_FRAME_TYPE_MKLAMBDA;
}
bool fus_compiler_frame_is_scope(int type){
    return fus_compiler_frame_is_root_scope(type) || type == FUS_COMPILER_FRAME_TYPE_SCOPE || type == FUS_COMPILER_FRAME_TYPE_MKARR;
}
bool fus_compiler_frame_has_vars(int type){
    return fus_compiler_frame_is_scope(type);
}
bool fus_compiler_frame_has_upvals(int type){
    return type == FUS_COMPILER_FRAME_TYPE_MKLAMBDA;
}
bool fus_compiler_frame_stack_size_bubbles_up(int type){
    return !fus_compiler_frame_is_root_scope(type) && type != FUS_COMPILER_FRAME_TYPE_MKARR;
}

struct fus_compiler_t *fus_compiler_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_compiler_t *compiler = malloc(sizeof(*compiler));
    if(compiler == NULL)return NULL;

    fus_stream_init(&compiler->stream, NULL);
    fus_token_init(&compiler->token);

    compiler->action_infos = action_infos;
    compiler->nametable = nametable;
    compiler->frame = NULL;

    compiler->debug_print_step = false;

    return compiler;
}

int fus_compiler_push_frame(struct fus_compiler_t *compiler, int type){
    struct fus_compiler_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->type = type;
    new_frame->parent = compiler->frame;

    new_frame->vars = NULL;
    if(fus_compiler_frame_has_vars(type)){
        new_frame->vars = fus_arr_create(0);
        if(new_frame->vars == NULL)return 1;
    }

    new_frame->upvals = NULL;
    if(fus_compiler_frame_has_upvals(type)){
        new_frame->upvals = fus_arr_create(0);
        if(new_frame->upvals == NULL)return 1;
    }

    new_frame->stack_size = fus_compiler_frame_initial_stack_size(type);
    if(!fus_compiler_frame_is_root_scope(type)){
        new_frame->stack_size += new_frame->parent == NULL? 0: new_frame->parent->stack_size;
    }

    new_frame->code = fus_arr_create(0);
    if(new_frame->code == NULL)return 1;

    fus_arr_attach(new_frame->vars, 1);
    fus_arr_attach(new_frame->upvals, 1);
    fus_arr_attach(new_frame->code, 1);

    compiler->frame = new_frame;
    return 0;
}

int fus_compiler_pop_frame(struct fus_compiler_t *compiler, struct fus_arr_t **code_ptr){
    struct fus_compiler_frame_t *old_frame = compiler->frame;
    struct fus_arr_t *code = old_frame->code;

    if(fus_compiler_frame_stack_size_bubbles_up(old_frame->type)){
        old_frame->parent->stack_size = old_frame->stack_size;
    }

    compiler->frame = old_frame->parent;

    fus_arr_detach(old_frame->vars, 1, true);
    fus_arr_detach(old_frame->upvals, 1, true);
    if(code_ptr != NULL){
        *code_ptr = old_frame->code;
        fus_arr_detach(old_frame->code, 1, false);
    } else fus_arr_detach(old_frame->code, 1, true);
    free(old_frame);

    return 0;
}

int fus_compiler_frame_get_var_offset(struct fus_compiler_frame_t *frame){
    int i = 0;
    while(!fus_compiler_frame_is_root_scope(frame->type)){
        frame = frame->parent;
        if(frame->vars != NULL)i += fus_arr_len(frame->vars);
    }
    return i;
}

int fus_compiler_frame_getvar(struct fus_compiler_frame_t *frame0, int y, int *i_ptr, bool *is_upval_ptr){
    bool DEBUG_GETVAR = false;

    struct fus_compiler_frame_t *frame = frame0;
    while(1){

        if(DEBUG_GETVAR)printf("# A FRAME\n");

        if(frame->vars != NULL){
            if(DEBUG_GETVAR)printf("# ...HAS VARS\n");
            int n_vars = fus_arr_len(frame->vars);
            for(int i = 0; i < n_vars; i++){
                if(fus_arr_get(frame->vars, i).u.y == y){
                    *i_ptr = i + fus_compiler_frame_get_var_offset(frame);
                    *is_upval_ptr = false;
                    return 0;
                }
            }
        }

        if(frame->upvals != NULL){
            if(DEBUG_GETVAR)printf("# ...HAS UPVALS\n");
            int n_upvals = fus_arr_len(frame->upvals);
            for(int i = 0; i < n_upvals; i++){
                if(fus_arr_get(frame->upvals, i).u.y == y){
                    *i_ptr = i;
                    *is_upval_ptr = true;
                    return 0;
                }
            }

            if(DEBUG_GETVAR)printf("# ...IS PUSHING AN UPVAL\n");

            /* push new upval in the assumption that when we exit [...] the var will be found in surrounding scope */
            RET_IF_NZ(fus_arr_push_r(frame->upvals, fus_value_sym(y)));
            int i = fus_arr_len(frame->upvals) - 1;

            *i_ptr = i;
            *is_upval_ptr = true;
            return 0;
        }

        if(fus_compiler_frame_is_root_scope(frame->type))return 2;
        frame = frame->parent;
    }
}

int fus_compiler_frame_setvar(struct fus_compiler_frame_t *frame0, int y, int *i_ptr){
    struct fus_compiler_frame_t *frame = frame0;
    while(frame != NULL){

        if(frame->vars != NULL){
            int n_vars = fus_arr_len(frame->vars);
            for(int i = 0; i < n_vars; i++){
                if(fus_arr_get(frame->vars, i).u.y == y){
                    *i_ptr = i + fus_compiler_frame_get_var_offset(frame);
                    return 0;
                }
            }
            break;
        }

        if(fus_compiler_frame_is_root_scope(frame->type))return 2;
        frame = frame->parent;
    }

    /* if variable not found, push it */
    {
        RET_IF_NZ(fus_arr_push_r(frame->vars, fus_value_sym(y)));
        /* We've pushed a new var; now figure out its offset */
        int i = fus_arr_len(frame->vars) - 1;
        *i_ptr = i + fus_compiler_frame_get_var_offset(frame);
        return 0;
    }
}

int fus_compiler_push_action(struct fus_compiler_t *compiler, enum fus_action_e action){
    struct fus_compiler_frame_t *frame = compiler->frame;
    struct fus_action_info_t *action_info = &compiler->action_infos[action];
    int action_stack_effect = action_info->signature_out_len - action_info->signature_in_len;

    if(frame->stack_size - action_info->signature_in_len < 0){
        fprintf(stderr, "%s: %i: Negative stack size\n", __func__, __LINE__);
        return 2;
    }

    RET_IF_NZ(fus_arr_push_r(frame->code, fus_value_int(action)));

    frame->stack_size += action_stack_effect;
    return 0;
}

int fus_compiler_push_value(struct fus_compiler_t *compiler, struct fus_value_t value){
    struct fus_compiler_frame_t *frame = compiler->frame;
    RET_IF_NZ(fus_arr_push_r(frame->code, value));
    return 0;
}




bool fus_compiler_is_compiling(struct fus_compiler_t *compiler){
    return compiler->stream.is_streaming;
}

void fus_compiler_load(struct fus_compiler_t *compiler, const char *s){
    fus_stream_init(&compiler->stream, s);
    fus_token_init(&compiler->token);
}

int fus_compiler_compile(struct fus_compiler_t *compiler){
    while(1){
        compiler->token = fus_stream_get_token(&compiler->stream);
        if(compiler->token.s_len == 0)return 0;

        if(compiler->debug_print_step){
            printf("\n");
            printf("COMPILING TOKEN: %.*s\n", compiler->token.s_len, compiler->token.s);
            printf("STACK SIZE: %i\n", compiler->frame->stack_size);
        }

        RET_IF_NZ(fus_compiler_compile_step(compiler));

        if(compiler->debug_print_step){
            printf("DONE COMPILING TOKEN\n");
            printf("STACK SIZE: %i\n", compiler->frame->stack_size);
        }
    }
    return 0;
}

int fus_compiler_compile_literal(struct fus_compiler_t *compiler, struct fus_value_t value){
    RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
    RET_IF_NZ(fus_compiler_push_value(compiler, value));
    return 0;
}

int fus_compiler_compile_step(struct fus_compiler_t *compiler){

    /* return codes:
     *
     *   0 - OK
     *   1 - mem error
     *   2 - compile error
     *   3 - quit
     *   4 - syscall
     */

    struct fus_token_t token = compiler->token;
    if(token.s[0] == '#'){
        /* It's a comment, ignore it */
    }else if(token.s_len == 5 && strncmp(token.s, "%exit", 5) == 0){
        return 3;
    }else if(token.s_len == 5 && strncmp(token.s, "%call", 5) == 0){
        if(compiler->frame->stack_size == 0){
            fprintf(stderr, "%s: %i: Can't call on an empty stack\n", __func__, __LINE__);
            return 2;
        }
        return 4;
    }else if(token.s_len == 5 && strncmp(token.s, "%void", 5) == 0){
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_void()));
    }else if(token.s_len == 5 && strncmp(token.s, "%true", 5) == 0){
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_bool(true)));
    }else if(token.s_len == 6 && strncmp(token.s, "%false", 6) == 0){
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_bool(false)));
    }else if(token.s_len == 1 && token.s[0] == '{'){
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_CALL));
        RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_CALL));
    }else if(token.s_len == 2 && strncmp(token.s, "?{", 2) == 0){
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_IF));
        RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_THEN));
    }else if(token.s_len == 2 && strncmp(token.s, "}{", 2) == 0){
        if(compiler->frame->type == FUS_COMPILER_FRAME_TYPE_THEN){
            int stack_diff = compiler->frame->stack_size - compiler->frame->parent->stack_size;
            struct fus_arr_t *code;
            RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));

            /* Undo the stack changes from the then-branch.
             * Now we'll compile the else-branch, and make sure stack effect is the same. */
            compiler->frame->stack_size -= stack_diff;

            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(stack_diff)));
            RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_ELSE));
        }else{
            fprintf(stderr, "%s: %i: Can't close block\n", __func__, __LINE__);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '}'){
        if(compiler->frame->type == FUS_COMPILER_FRAME_TYPE_CALL){
            struct fus_arr_t *code;
            RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
        }else if(compiler->frame->type == FUS_COMPILER_FRAME_TYPE_ELSE){
            int else_stack_diff = compiler->frame->stack_size - compiler->frame->parent->stack_size;
            struct fus_arr_t *code;
            RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));

            struct fus_value_t then_stack_diff_value;
            RET_IF_NZ(fus_arr_pop_r(compiler->frame->code, &then_stack_diff_value));
            int then_stack_diff = then_stack_diff_value.u.i;

            if(then_stack_diff != else_stack_diff){
                fprintf(stderr, "%s: %i: Stack effects of if-branches don't match: %i vs %i\n", __func__, __LINE__,
                    then_stack_diff, else_stack_diff);
                return 2;
            }
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
        }else{
            fprintf(stderr, "%s: %i: Can't close block\n", __func__, __LINE__);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '('){
        RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_SCOPE));
    }else if(token.s_len == 2 && strncmp(token.s, "'(", 2) == 0){
        RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_MKARR));
    }else if(token.s_len == 1 && token.s[0] == ')'){
        if(compiler->frame->parent != NULL && compiler->frame->type == FUS_COMPILER_FRAME_TYPE_SCOPE){
            struct fus_arr_t *code;
            RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_CALL));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
        }else if(compiler->frame->type == FUS_COMPILER_FRAME_TYPE_MKARR){
            int arr_len = compiler->frame->stack_size - compiler->frame->parent->stack_size;
            if(arr_len < 0){
                fprintf(stderr, "%s: %i: Mkarr with len %i (expected: >= 0)\n", __func__, __LINE__, arr_len);
                return 2;
            }

            struct fus_arr_t *code;
            RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));

            /* usually taken care of by pop_frame, but mkarr is "special" */
            compiler->frame->stack_size++;

            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_MKARR_CALL));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_MKARR));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(arr_len)));
        }else{
            fprintf(stderr, "%s: %i: Can't close scope\n", __func__, __LINE__);
            return 2;
        }
    }else if(token.s_len == 1 && token.s[0] == '['){
        RET_IF_NZ(fus_compiler_push_frame(compiler, FUS_COMPILER_FRAME_TYPE_MKLAMBDA));
    }else if(token.s_len == 1 && token.s[0] == ']'){
        if(compiler->frame->parent == NULL || compiler->frame->type != FUS_COMPILER_FRAME_TYPE_MKLAMBDA){
            fprintf(stderr, "%s: %i: Can't close lambda\n", __func__, __LINE__);
            return 2;
        }else if(compiler->frame->stack_size != 1){
            fprintf(stderr, "%s: %i: Finished lambda with stack size %i (expected: 1)\n", __func__, __LINE__,
                compiler->frame->stack_size);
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
                if(e == 2)fprintf(stderr, "%s: %i: Can't find name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
                return e;
            }

            RET_IF_NZ(fus_arr_push_r(template_upvals, fus_value_bool(is_upval)));
            RET_IF_NZ(fus_arr_push_r(template_upvals, fus_value_int(i)));
        }

        struct fus_arr_t *code;
        RET_IF_NZ(fus_compiler_pop_frame(compiler, &code));
        RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_MKLAMBDA));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(template_upvals)));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(n_template_vars)));
        RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_arr(code)));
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
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_compiler_push_value(compiler, value));
        }
    }else if(isdigit(token.s[0]) || (token.s_len >= 2 && (token.s[0] == '-' || token.s[0] == '+') && isdigit(token.s[1]))){
        int i;
        if(parse_int(token.s, token.s_len, &i)){
            fprintf(stderr, "%s: %i: Can't parse int: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(i)));
        }
    }else if(isnamechar(token.s[0])){
        if(!check_name(token.s, token.s_len)){
            fprintf(stderr, "%s: %i: Can't parse name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            int y = fus_nametable_get_y(compiler->nametable, token.s, token.s_len);
            if(y < 0)return 1;

            int i;
            bool is_upval;
            int e = fus_compiler_frame_getvar(compiler->frame, y, &i, &is_upval);
            if(e != 0){
                if(e == 2)fprintf(stderr, "%s: %i: Can't find name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
                return e;
            }

            RET_IF_NZ(fus_compiler_push_action(compiler, is_upval? FUS_ACTION_GETUPVAL: FUS_ACTION_GETVAR));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(i)));
        }
    }else if(token.s_len >= 2 && token.s[0] == '=' && isnamechar(token.s[1])){
        if(!check_name(token.s+1, token.s_len-1)){
            fprintf(stderr, "%s: %i: Can't parse name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            int y = fus_nametable_get_y(compiler->nametable, token.s+1, token.s_len-1);
            if(y < 0)return 1;

            int i;
            int e = fus_compiler_frame_setvar(compiler->frame, y, &i);
            if(e != 0){
                if(e == 2)fprintf(stderr, "%s: %i: Can't find name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
                return e;
            }

            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_SETVAR));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_int(i)));
        }
    }else if(token.s_len >= 2 && token.s[0] == '`' && isnamechar(token.s[1])){
        if(!check_name(token.s+1, token.s_len-1)){
            fprintf(stderr, "%s: %i: Can't parse name: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            int y = fus_nametable_get_y(compiler->nametable, token.s+1, token.s_len-1);
            if(y < 0)return 1;

            RET_IF_NZ(fus_compiler_push_action(compiler, FUS_ACTION_LITERAL));
            RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_sym(y)));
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
            fprintf(stderr, "%s: %i: Can't parse token: %.*s\n", __func__, __LINE__, token.s_len, token.s);
            return 2;
        }else{
            RET_IF_NZ(fus_compiler_push_action(compiler, action_info_index));
            if(action_info.sym_suffixed){
                int y = fus_nametable_get_y(compiler->nametable, token.s+action_info_token_len,
                    token.s_len-action_info_token_len);
                if(y < 0)return 1;
                RET_IF_NZ(fus_compiler_push_value(compiler, fus_value_sym(y)));
            }
        }
    }
    return 0;
}


