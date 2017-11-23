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

/*
void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info){
    fprintf(f, "%s", string_or_NULL(action_info->name));
    fprintf(f, " (%s):", string_or_NULL(action_info->token));
    fprintf(f, " [%s] -> [%s]", string_or_NULL(action_info->signature_in), string_or_NULL(action_info->signature_out));
}
*/

/*
    const char *name;
    const char *token;
    bool sym_suffixed;
    int signature_in_len;
    const char *signature_in;
    int signature_out_len;
    const char *signature_out;
    int n_args;
    fus_action_callback_f *callback;
*/

void fus_fun_code_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *code, int indent, int depth, bool is_fusb){
    int code_len = fus_arr_len(code);
    bool need_separator = false;

    for(int i = 0; i < code_len;){
        int action = fus_arr_get(code, i).u.i;
        struct fus_action_info_t *action_info = &action_infos[action];

        if(need_separator)fus_repr_separator(f, indent, depth);

        if(action == FUS_ACTION_GETVAR){
            fprintf(f, "x%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else if(action == FUS_ACTION_SETVAR){
            fprintf(f, "=x%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else if(action == FUS_ACTION_GETUPVAL){
            fprintf(f, "y%i", fus_arr_get(code, i + 1).u.i);
            need_separator = true;
        }else{
            need_separator = strlen(action_info->token) != 0;
            fprintf(f, "%s", action_info->token);

            i++;
            int arg_i = 0;
            int n_args = action_info->n_args;
            if(action_info->sym_suffixed){
                int y = fus_arr_get(code, i + arg_i).u.y;
                const char *name = fus_nametable_get_name(nametable, y);
                if(strlen(name) != 0)need_separator = true;
                fprintf(f, "%s", name);
                arg_i++;
            }

            while(arg_i < action_info->n_args){
                if(need_separator)fus_repr_separator(f, indent, depth);
                need_separator = true;
                fus_value_repr(f, action_infos, nametable, fus_arr_get(code, i + arg_i), indent, depth+1, is_fusb);
                arg_i++;
            }

        }
        i += action_info->n_args;
    }
}

void fus_fun_repr(FILE *f, struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable, struct fus_arr_t *a, int indent, int depth, bool is_fusb){
    fprintf(f, "[");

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
            fus_fun_code_repr(f, action_infos, nametable, code, indent, depth+1, is_fusb);
        }
        fus_repr_break(f, indent, depth);
    }

    fus_repr_tabs(f, indent, depth);
    fprintf(f, "]");
}

