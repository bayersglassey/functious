
#include "includes.h"



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        const struct nametable_t *nametable;
        const struct lambda_template_t *lambda_templates;
        const struct action_block_t *current_action_block;
        const char *current_action;
    };
#endif

