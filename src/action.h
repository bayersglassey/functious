#ifndef _FUS_ACTION_H_
#define _FUS_ACTION_H_



enum fus_action_e {
    FUS_ACTION_NONE,
    FUS_ACTION_DUP, FUS_ACTION_DROP, FUS_ACTION_SWAP,
    FUS_ACTION_NIP, FUS_ACTION_TUCK, FUS_ACTION_OVER,
    FUS_ACTION_INT_LITERAL, FUS_ACTION_INT_ADD,
    FUS_ACTIONS
};


struct fus_action_info_t {
    const char *name;
    const char *token;
    const char *signature;
};


void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]);
void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]);

#endif