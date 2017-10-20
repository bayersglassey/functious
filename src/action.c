
#include <stdio.h>
#include <stdlib.h>

#include "action.h"


void fus_action_info_init(struct fus_action_info_t *action_info,
    const char *name, const char *token, const char *signature
){
    action_info->name = name;
    action_info->token = token;
    action_info->signature = signature;
}

void fus_action_info_cleanup(struct fus_action_info_t *action_info){
}


void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_init(&action_infos[i], NULL, NULL, NULL);
    }
    #define FUS_ACTION_INFO_INIT(NAME, token, signature) fus_action_info_init(&action_infos[FUS_ACTION_##NAME], #NAME, token, signature);
    FUS_ACTION_INFO_INIT(DUP, "%dup", "*:00")
    FUS_ACTION_INFO_INIT(DROP, "%drop", "*:")
    FUS_ACTION_INFO_INIT(SWAP, "%swap", "**:01")
    FUS_ACTION_INFO_INIT(NIP, "%nip", "**:0")
    FUS_ACTION_INFO_INIT(TUCK, "%tuck", "**:010")
    FUS_ACTION_INFO_INIT(OVER, "%over", "**:101")
    FUS_ACTION_INFO_INIT(INT_LITERAL, "", ":i")
    FUS_ACTION_INFO_INIT(INT_ADD, "++", "ii:1")
}

void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_cleanup(&action_infos[i]);
    }
}

