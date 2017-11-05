
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "action_info.h"
#include "arr.h"
#include "state.h"
#include "util/string_utils.h"


void fus_action_info_init(struct fus_action_info_t *action_info,
    const char *name, const char *token,
    const char *signature_in, const char *signature_out,
    int n_args, fus_action_callback_f *callback
){
    action_info->name = name;
    action_info->token = token;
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



int fus_action_callback_mkvoid(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.v = args[0].arg; return 0;
}
int fus_action_callback_mkbool(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.b = args[0].arg; return 0;
}
int fus_action_callback_mkint(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.i = args[0].arg; return 0;
}
int fus_action_callback_mksym(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.y = args[0].arg; return 0;
}

int fus_action_callback_isvoid(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_VOID; return 0;
}
int fus_action_callback_isbool(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_BOOL; return 0;
}
int fus_action_callback_isint(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_INT; return 0;
}
int fus_action_callback_issym(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_SYM; return 0;
}

int fus_action_callback_getvar(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    int i = args[0].arg;
    if(i < 0){
        fprintf(stderr, "Could not get negative var -%i\n", i);
        return 2;
    }else if(i >= frame->var_env.n_values){
        fprintf(stderr, "Could not get var %i of var_env with only %i values\n", i, frame->var_env.n_values);
        return 2;
    }
    outs[0] = frame->var_env.values[i];
    fus_value_attach(outs[0], 1);
    return 0;
}
int fus_action_callback_setvar(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    int i = args[0].arg;
    if(i < 0){
        fprintf(stderr, "Could not set negative var -%i\n", i);
        return 2;
    }else if(i >= frame->var_env.n_values){
        fprintf(stderr, "Could not set var %i of var_env with only %i values\n", i, frame->var_env.n_values);
        return 2;
    }
    fus_value_detach(frame->var_env.values[i], 1);
    frame->var_env.values[i] = ins[0];
    fus_value_attach(ins[0], 1);
    return 0;
}


int fus_action_callback_int_literal(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.i = args[0].arg; return 0;
}

int fus_action_callback_int_add(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.i += ins[0].u.i; return 0;
}

int fus_action_callback_arr_len(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    outs[0].u.i = fus_arr_len(ins[0].u.a); return 0;
}
int fus_action_callback_arr_push_l(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    return fus_arr_alloc(&outs[0].u.a) || fus_arr_push_l(outs[0].u.a, ins[0]);
}
int fus_action_callback_arr_pop_l (struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    if(fus_arr_len(outs[1].u.a) == 0){/* outs[0] = fus_value_void(0); */ outs[1] = fus_value_void(0);};
    return fus_arr_pop_l(outs[1].u.a, &outs[0]);
}
int fus_action_callback_arr_push_r(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    return fus_arr_alloc(&outs[0].u.a) || fus_arr_push_r(outs[0].u.a, ins[0]);
}
int fus_action_callback_arr_pop_r (struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    if(fus_arr_len(outs[1].u.a) == 0){/* outs[0] = fus_value_void(0); */ outs[1] = fus_value_void(0);};
    return fus_arr_pop_r(outs[1].u.a, &outs[0]);
}

int fus_action_callback_print_stack(struct fus_state_t *state, struct fus_frame_t *frame, struct fus_value_t ins[], struct fus_value_t outs[], union fus_codepoint_u *args){
    fus_state_repr(stdout, state, 2, 0, true); printf("\n");
    return 0;
}

void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_init(&action_infos[i], NULL, NULL, NULL, NULL, 0, NULL);
    }

    #define FUS_ACTION_INFO_INIT(NAME, token, signature_in, signature_out, n_args, callback) \
        fus_action_info_init(&action_infos[FUS_ACTION_##NAME], #NAME, token, \
        signature_in, signature_out, n_args, callback); \

    /* NOTE: the signatures are 'backwards', that is, TOS is at left.
    That's because C strings are silly and we can't easily iterate over
    them right-to-left. */

    FUS_ACTION_INFO_INIT(NONE, "", "", "", 0, NULL)

    FUS_ACTION_INFO_INIT(MKVOID, "", "", "v", 1, &fus_action_callback_mkvoid)
    FUS_ACTION_INFO_INIT(MKBOOL, "", "", "b", 1, &fus_action_callback_mkbool)
    FUS_ACTION_INFO_INIT(MKINT , "", "", "i", 1, &fus_action_callback_mkint )
    FUS_ACTION_INFO_INIT(MKSYM , "", "", "y", 1, &fus_action_callback_mksym )
    FUS_ACTION_INFO_INIT(MKARR , "", "", "a", 0, NULL)

    FUS_ACTION_INFO_INIT(ISVOID, "", "*", "b", 0, &fus_action_callback_isvoid)
    FUS_ACTION_INFO_INIT(ISBOOL, "", "*", "b", 0, &fus_action_callback_isbool)
    FUS_ACTION_INFO_INIT(ISINT , "", "*", "b", 0, &fus_action_callback_isint )
    FUS_ACTION_INFO_INIT(ISSYM , "", "*", "b", 0, &fus_action_callback_issym )

    FUS_ACTION_INFO_INIT(GETVAR, "x", "", "*", 1, &fus_action_callback_getvar)
    FUS_ACTION_INFO_INIT(GETUPVAL, "x", "", "*", 1, NULL)
    FUS_ACTION_INFO_INIT(SETVAR, "=x", "*", "", 1, &fus_action_callback_setvar)

    FUS_ACTION_INFO_INIT(DUP, "%dup", "*", "00", 0, NULL)
    FUS_ACTION_INFO_INIT(DROP, "%drop", "*", "", 0, NULL)
    FUS_ACTION_INFO_INIT(SWAP, "%swap", "**", "01", 0, NULL)
    FUS_ACTION_INFO_INIT(NIP, "%nip", "**", "0", 0, NULL)
    FUS_ACTION_INFO_INIT(TUCK, "%tuck", "**", "010", 0, NULL)
    FUS_ACTION_INFO_INIT(OVER, "%over", "**", "101", 0, NULL)

    FUS_ACTION_INFO_INIT(INT_LITERAL, "", "", "i", 1, &fus_action_callback_int_literal)
    FUS_ACTION_INFO_INIT(INT_ADD, "++", "ii", "1", 0, &fus_action_callback_int_add)

    FUS_ACTION_INFO_INIT(ARR_LEN, "%len", "a", "i", 0, &fus_action_callback_arr_len)
    FUS_ACTION_INFO_INIT(ARR_PUSH_L, "=<<", "a*", "1", 0, &fus_action_callback_arr_push_l)
    FUS_ACTION_INFO_INIT(ARR_POP_L,   "<<", "a", "0*", 0, &fus_action_callback_arr_pop_l )
    FUS_ACTION_INFO_INIT(ARR_PUSH_R, "=>>", "a*", "1", 0, &fus_action_callback_arr_push_r)
    FUS_ACTION_INFO_INIT(ARR_POP_R,   ">>", "a", "0*", 0, &fus_action_callback_arr_pop_r )

    FUS_ACTION_INFO_INIT(PRINT_STACK, "", "", "", 0, &fus_action_callback_print_stack)

    for(int i = 0; i < FUS_ACTIONS; i++){
        // fus_action_info_print(stdout, &action_infos[i]); printf("\n");
    }
}

void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_cleanup(&action_infos[i]);
    }
}

