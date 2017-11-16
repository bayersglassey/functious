
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "action_info.h"
#include "arr.h"
#include "util/string_utils.h"


void fus_action_info_init(struct fus_action_info_t *action_info,
    const char *name, const char *token, bool sym_suffixed,
    const char *signature_in, const char *signature_out,
    int n_args, fus_action_callback_f *callback
){
    action_info->name = name;
    action_info->token = token;
    action_info->sym_suffixed = sym_suffixed;
    action_info->signature_in_len = signature_in == NULL? 0: strlen(signature_in);
    action_info->signature_in = signature_in;
    action_info->signature_out_len = signature_out == NULL? 0: strlen(signature_out);
    action_info->signature_out = signature_out;
    action_info->n_args = n_args;
    action_info->callback = callback;
}

void fus_action_info_cleanup(struct fus_action_info_t *action_info){
}

void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info){
    fprintf(f, "%s", string_or_NULL(action_info->name));
    fprintf(f, " (%s):", string_or_NULL(action_info->token));
    fprintf(f, " [%s] -> [%s]", string_or_NULL(action_info->signature_in), string_or_NULL(action_info->signature_out));
}



int fus_action_callback_literal(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0] = args[0]; fus_value_attach(outs[0], 1); return 0;
}

int fus_action_callback_isvoid(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_VOID; return 0;
}
int fus_action_callback_isbool(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_BOOL; return 0;
}
int fus_action_callback_isint(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_INT; return 0;
}
int fus_action_callback_issym(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_SYM; return 0;
}

int fus_action_callback_getvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int i = args[0].u.i;
    int n_vars = fus_arr_len(runtime->frame->vars);
    if(i < 0){
        fprintf(stderr, "Could not get negative var -%i\n", i);
        return 2;
    }else if(i >= n_vars){
        fprintf(stderr, "Could not get var %i of array of %i vars\n", i, n_vars);
        return 2;
    }
    outs[0] = fus_arr_get(runtime->frame->vars, i);
    fus_value_attach(outs[0], 1);
    return 0;
}
int fus_action_callback_setvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int i = args[0].u.i;
    int n_vars = fus_arr_len(runtime->frame->vars);
    if(i < 0){
        fprintf(stderr, "Could not set negative var -%i\n", i);
        return 2;
    }else if(i >= n_vars){
        fprintf(stderr, "Could not set var %i of array of %i vars\n", i, n_vars);
        return 2;
    }
    fus_arr_set(runtime->frame->vars, i, ins[0]);
    return 0;
}


int fus_action_callback_int_pos(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = ins[0].u.i; return 0;
}
int fus_action_callback_int_add(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i += ins[0].u.i; return 0;
}

int fus_action_callback_arr_len(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = fus_arr_len(ins[0].u.a); return 0;
}
int fus_action_callback_arr_push_l(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    return fus_arr_alloc(&outs[0].u.a) || fus_arr_push_l(outs[0].u.a, ins[0]);
}
int fus_action_callback_arr_pop_l (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[1].u.a) == 0){/* outs[0] = fus_value_void(0); */ outs[1] = fus_value_void(0);};
    return fus_arr_pop_l(outs[1].u.a, &outs[0]);
}
int fus_action_callback_arr_push_r(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    return fus_arr_alloc(&outs[0].u.a) || fus_arr_push_r(outs[0].u.a, ins[0]);
}
int fus_action_callback_arr_pop_r (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[1].u.a) == 0){/* outs[0] = fus_value_void(0); */ outs[1] = fus_value_void(0);};
    return fus_arr_pop_r(outs[1].u.a, &outs[0]);
}

int fus_action_callback_print_stack(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int stack_len = fus_arr_len(runtime->frame->stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(runtime->frame->stack, i);
        fus_value_repr(stdout, runtime->nametable, value, 2, 0, true); printf("\n");
    }
    return 0;
}

void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_init(&action_infos[i], NULL, NULL, false, NULL, NULL, 0, NULL);
    }

    #define FUS_ACTION_INFO_INIT(NAME, token, sym_suffixed, signature_in, signature_out, n_args, callback) \
        fus_action_info_init(&action_infos[FUS_ACTION_##NAME], #NAME, token, sym_suffixed, \
        signature_in, signature_out, n_args, callback); \

    /* NOTE: the signatures are 'backwards', that is, TOS is at left.
    That's because C strings are silly and we can't easily iterate over
    them right-to-left. */

    FUS_ACTION_INFO_INIT(NONE, "", false, "", "", 0, NULL)

    FUS_ACTION_INFO_INIT(LITERAL, "", false, "", "*", 1, &fus_action_callback_literal)
    FUS_ACTION_INFO_INIT(SCOPE, "", false, "", "", 1, NULL)
    FUS_ACTION_INFO_INIT(MKLAMBDA, "", false, "", "f", 3, NULL)

    FUS_ACTION_INFO_INIT(ISVOID, "", false, "*", "b", 0, &fus_action_callback_isvoid)
    FUS_ACTION_INFO_INIT(ISBOOL, "", false, "*", "b", 0, &fus_action_callback_isbool)
    FUS_ACTION_INFO_INIT(ISINT , "", false, "*", "b", 0, &fus_action_callback_isint )
    FUS_ACTION_INFO_INIT(ISSYM , "", false, "*", "b", 0, &fus_action_callback_issym )

    FUS_ACTION_INFO_INIT(GETVAR, "", true, "", "*", 1, &fus_action_callback_getvar)
    FUS_ACTION_INFO_INIT(GETUPVAL, "", true, "", "*", 1, NULL)
    FUS_ACTION_INFO_INIT(SETVAR, "=", true, "*", "", 1, &fus_action_callback_setvar)

    FUS_ACTION_INFO_INIT(DUP, "%dup", false, "*", "00", 0, NULL)
    FUS_ACTION_INFO_INIT(DROP, "%drop", false, "*", "", 0, NULL)
    FUS_ACTION_INFO_INIT(SWAP, "%swap", false, "**", "01", 0, NULL)
    FUS_ACTION_INFO_INIT(NIP, "%nip", false, "**", "0", 0, NULL)
    FUS_ACTION_INFO_INIT(TUCK, "%tuck", false, "**", "010", 0, NULL)
    FUS_ACTION_INFO_INIT(OVER, "%over", false, "**", "101", 0, NULL)

    FUS_ACTION_INFO_INIT(INT_POS, "+", false, "i", "0", 0, &fus_action_callback_int_pos)
    FUS_ACTION_INFO_INIT(INT_ADD, "++", false, "ii", "1", 0, &fus_action_callback_int_add)

    FUS_ACTION_INFO_INIT(ARR_LEN, "%len", false, "a", "i", 0, &fus_action_callback_arr_len)
    FUS_ACTION_INFO_INIT(ARR_PUSH_L, "=<<", false, "a*", "1", 0, &fus_action_callback_arr_push_l)
    FUS_ACTION_INFO_INIT(ARR_POP_L,   "<<", false, "a", "0*", 0, &fus_action_callback_arr_pop_l )
    FUS_ACTION_INFO_INIT(ARR_PUSH_R, "=>>", false, "a*", "1", 0, &fus_action_callback_arr_push_r)
    FUS_ACTION_INFO_INIT(ARR_POP_R,   ">>", false, "a", "0*", 0, &fus_action_callback_arr_pop_r )

    FUS_ACTION_INFO_INIT(PRINT_STACK, "", false, "", "", 0, &fus_action_callback_print_stack)

    for(int i = 0; i < FUS_ACTIONS; i++){
        // fus_action_info_print(stdout, &action_infos[i]); printf("\n");
    }
}

void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_cleanup(&action_infos[i]);
    }
}

