
#include <stdio.h>
#include <stdlib.h>

#include "action_info.h"


void fus_action_info_init(struct fus_action_info_t *action_info,
    const char *name, const char *token,
    const char *signature_in, const char *signature_out,
    fus_action_callback_f *callback
){
    action_info->name = name;
    action_info->token = token;
    action_info->signature_in = signature_in;
    action_info->signature_out = signature_out;
    action_info->callback = callback;
}

void fus_action_info_cleanup(struct fus_action_info_t *action_info){
}


int fus_action_callback_int_literal(struct fus_state_t *state, struct fus_value_t ins[], struct fus_value_t outs[], int args[]){
    outs[0].u.i = args[0]; return 0;
}

int fus_action_callback_int_add(struct fus_state_t *state, struct fus_value_t ins[], struct fus_value_t outs[], int args[]){
    outs[0].u.i += ins[0].u.i; return 0;
}

void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_init(&action_infos[i], NULL, NULL, NULL, NULL, NULL);
    }

    #define FUS_ACTION_INFO_INIT(NAME, token, signature_in, signature_out, callback) \
        fus_action_info_init(&action_infos[FUS_ACTION_##NAME], #NAME, token, \
        signature_in, signature_out, callback); \

    /* NOTE: the signatures are 'backwards', that is, TOS is at left.
    That's because C strings are silly and we can't easily iterate over
    them right-to-left. */
    FUS_ACTION_INFO_INIT(DUP, "%dup", "*", "00", NULL)
    FUS_ACTION_INFO_INIT(DROP, "%drop", "*", "", NULL)
    FUS_ACTION_INFO_INIT(SWAP, "%swap", "**", "10", NULL)
    FUS_ACTION_INFO_INIT(NIP, "%nip", "**", "0", NULL)
    FUS_ACTION_INFO_INIT(TUCK, "%tuck", "**", "010", NULL)
    FUS_ACTION_INFO_INIT(OVER, "%over", "**", "101", NULL)
    FUS_ACTION_INFO_INIT(INT_LITERAL, "", "", "i", &fus_action_callback_int_literal)
    FUS_ACTION_INFO_INIT(INT_ADD, "++", "ii", "1", &fus_action_callback_int_add)
}

void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_cleanup(&action_infos[i]);
    }
}

