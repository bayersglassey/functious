
#include "includes.h"
#include "actions.h"

#if INTERFACE
#   include <stdlib.h> /* size_t */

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


int action_block_push_action(struct action_block_t *action_block, char action, size_t n_extra_bytes){
    // we need to check whether 1 + n_extra_bytes is available in action_block->actions
    // if not... we do ACTION_JUMP, right? Or ACTION_NONE or whatever.
    // and we push a new block.
    return 0;
}


