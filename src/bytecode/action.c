
#include "includes.h"
#include "actions.h"

#if INTERFACE

#   define ACTION_BLOCK_ACTIONS_LEN 256

    struct action_block_t {
        char actions[ACTION_BLOCK_ACTIONS_LEN];
        struct action_block_t *next;
    };
#endif

struct action_block_t *make_action_block(struct action_block_t *next){
    struct action_block_t *action_block = malloc(sizeof(*action_block));
    if(action_block == NULL)return NULL;
    memset(action_block->actions, ACTION_NONE, sizeof(*action_block) * ACTION_BLOCK_ACTIONS_LEN);
    action_block->next = next;
    return action_block;
}
