#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "fun.h"
#include "arr.h"
#include "obj.h"
#include "util/string_utils.h"


void fus_fun_code_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *code,
    const char *txt_open, const char *txt_close,
    int indent, int old_depth, bool is_fusb
){
    int depth = old_depth + 1;
    int code_len = fus_arr_len(code);
    bool need_separator = false;

    if(txt_open != NULL){
        fus_repr_tabs(f, indent, old_depth);
        fprintf(f, txt_open);
    }

    fprintf(f, "#%i ", code->header.refcount);
    fus_repr_break(f, indent, old_depth);

    for(int i = 0; i < code_len; i++){
        int action = fus_arr_get(code, i).u.i;
        struct fus_action_info_t *action_info = &action_infos[action];

        if(need_separator)fus_repr_separator(f, indent, depth);

        if(action == FUS_ACTION_CALL){
            struct fus_arr_t *call_code = fus_arr_get(code, i + 1).u.a;
            fus_fun_code_repr(f, action_infos, nametable, call_code, "{", "}", indent, depth, is_fusb);
            need_separator = true;
        }else if(action == FUS_ACTION_MKARR_CALL){
            struct fus_arr_t *call_code = fus_arr_get(code, i + 1).u.a;
            fus_fun_code_repr(f, action_infos, nametable, call_code, "'(", ")", indent, depth, is_fusb);
            need_separator = true;

            /* in addition to its argument, MKARR_CALL consumes the MKARR (and its argument) which are assumed to follow */
            i += 2;
        }else if(action == FUS_ACTION_MKLAMBDA){
            struct fus_arr_t *template_code = fus_arr_get(code, i + 1).u.a;
            fus_fun_code_repr(f, action_infos, nametable, template_code, "[", "]", indent, depth, is_fusb);
            need_separator = true;
        }else if(action == FUS_ACTION_IF){
            struct fus_arr_t *then_code = fus_arr_get(code, i + 1).u.a;
            struct fus_arr_t *else_code = fus_arr_get(code, i + 2).u.a;
            fus_repr_tabs(f, indent, depth);
            fprintf(f, "?");
            fus_fun_code_repr(f, action_infos, nametable, then_code, "{", "}", indent, depth, is_fusb);
            fus_fun_code_repr(f, action_infos, nametable, else_code, "{", "}", indent, depth, is_fusb);
            need_separator = true;
        }else{
            if(action == FUS_ACTION_LITERAL){
                need_separator = false;
            }else if(strlen(action_info->token) == 0){
                fus_repr_tabs(f, indent, depth);
                fprintf(f, "<PLEASE IMPLEMENT REPR FOR ACTION %s>", action_info->name);
                need_separator = true;
            }else{
                fus_repr_tabs(f, indent, depth);
                fprintf(f, "%s", action_info->token);
                need_separator = true;
            }

            int arg_i = 0;
            int n_args = action_info->n_args;
            if(action_info->sym_suffixed){
                int y = fus_arr_get(code, i + 1 + arg_i).u.y;
                const char *name = fus_nametable_get_name(nametable, y);
                if(strlen(name) != 0)need_separator = true;
                fprintf(f, "%s", name);
                arg_i++;
            }

            while(arg_i < action_info->n_args){
                if(need_separator)fus_repr_separator(f, indent, depth);
                need_separator = true;
                fus_value_repr(f, action_infos, nametable, fus_arr_get(code, i + 1 + arg_i), indent, depth, is_fusb);
                arg_i++;
            }

        }
        i += action_info->n_args;
    }

    if(txt_close != NULL){
        fus_repr_break(f, indent, old_depth);
        fus_repr_tabs(f, indent, old_depth);
        fprintf(f, txt_close);
    }
}

void fus_fun_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *a, int indent, int depth, bool is_fusb){
    fprintf(f, "[");

    if(a != NULL){
        fprintf(f, "#%i ", a->header.refcount);
        fus_repr_break(f, indent, depth);

        struct fus_arr_t *code = fus_arr_get(a, 0).u.a;
        struct fus_arr_t *stack = fus_arr_get(a, 1).u.a;
        struct fus_arr_t *vars = fus_arr_get(a, 2).u.a;

        fus_arr_repr_inner(f, action_infos, nametable, stack, indent, depth+1, is_fusb);
        fus_obj_repr_inner(f, action_infos, nametable, vars, indent, depth+1, is_fusb);
        fus_fun_code_repr(f, action_infos, nametable, code, NULL, NULL, indent, depth, is_fusb);

        fus_repr_break(f, indent, depth);
    }

    fus_repr_tabs(f, indent, depth);
    fprintf(f, "]");
}

