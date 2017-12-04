#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "fun.h"
#include "arr.h"
#include "util/string_utils.h"


void fus_fun_code_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *code,
    int code_index,
    const char *txt_open, const char *txt_close,
    int indent, int old_depth, bool is_fusb
){
    int depth = old_depth + 1;
    int code_len = fus_arr_len(code);
    bool need_separator = false;

    fus_repr_tabs(f, indent, old_depth);
    fprintf(f, txt_open);
    fprintf(f, "#%i ", code->refcount);
    fus_repr_break(f, indent, old_depth);

    for(int i = code_index; i < code_len; i++){
        int action = fus_arr_get(code, i).u.i;
        struct fus_action_info_t *action_info = &action_infos[action];

        if(need_separator)fus_repr_separator(f, indent, depth);

        if(action == FUS_ACTION_GETVAR){
            fus_repr_tabs(f, indent, depth);
            fprintf(f, "x%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else if(action == FUS_ACTION_SETVAR){
            fus_repr_tabs(f, indent, depth);
            fprintf(f, "=x%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else if(action == FUS_ACTION_GETUPVAL){
            fus_repr_tabs(f, indent, depth);
            fprintf(f, "y%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else if(action == FUS_ACTION_CALL){
            struct fus_arr_t *call_code = fus_arr_get(code, i + 1).u.a;
            fus_fun_code_repr(f, action_infos, nametable, call_code, 0, "{", "}", indent, depth, is_fusb);
            need_separator = true;
        }else if(action == FUS_ACTION_MKARR_CALL){
            struct fus_arr_t *call_code = fus_arr_get(code, i + 1).u.a;
            fus_fun_code_repr(f, action_infos, nametable, call_code, 0, "'(", ")", indent, depth, is_fusb);
            need_separator = true;

            /* in addition to its argument, MKARR_CALL consumes the MKARR (and its argument) which are assumed to follow */
            i += 2;
        }else if(action == FUS_ACTION_MKLAMBDA){
            struct fus_arr_t *template_upvals = fus_arr_get(code, i + 1).u.a;
            int template_n_vars = fus_arr_get(code, i + 2).u.i;
            struct fus_arr_t *template_code = fus_arr_get(code, i + 3).u.a;
            fus_fun_code_repr(f, action_infos, nametable, template_code, 0, "[", "]", indent, depth, is_fusb);
            need_separator = true;
        }else if(action == FUS_ACTION_IF){
            struct fus_arr_t *then_code = fus_arr_get(code, i + 1).u.a;
            struct fus_arr_t *else_code = fus_arr_get(code, i + 2).u.a;
            fus_repr_tabs(f, indent, depth);
            fprintf(f, "?");
            fus_fun_code_repr(f, action_infos, nametable, then_code, 0, "{", "}", indent, depth, is_fusb);
            fus_fun_code_repr(f, action_infos, nametable, else_code, 0, "{", "}", indent, depth, is_fusb);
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

    fus_repr_break(f, indent, old_depth);
    fus_repr_tabs(f, indent, old_depth);
    fprintf(f, txt_close);
}

void fus_fun_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *a, int indent, int depth, bool is_fusb){
    //fprintf(f, "[");

    int REPR_AS_ARR = false;

    if(a != NULL){
        fprintf(f, "#%i ", a->refcount);
        fus_repr_break(f, indent, depth);
        if(REPR_AS_ARR){
            fus_value_repr(f, action_infos, nametable, fus_arr_get(a, 0), indent, depth+1, is_fusb);
            fus_repr_separator(f, indent, depth);
            fus_value_repr(f, action_infos, nametable, fus_arr_get(a, 1), indent, depth+1, is_fusb);
            fus_repr_separator(f, indent, depth);
            fus_value_repr(f, action_infos, nametable, fus_arr_get(a, 2), indent, depth+1, is_fusb);
        }else{
            struct fus_arr_t *code = fus_arr_get(a, 2).u.a;
            fus_fun_code_repr(f, action_infos, nametable, code, 0, "[", "]", indent, depth, is_fusb);
        }
        //fus_repr_break(f, indent, depth);
    }

    //fus_repr_tabs(f, indent, depth);
    //fprintf(f, "]");
}

