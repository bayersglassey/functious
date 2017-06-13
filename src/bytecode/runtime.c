
#include "includes.h"



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        const struct nametable_t *nametable;
        const char *current_action;
    };
#endif


struct runtime_t *make_runtime(const struct nametable_t *nametable, const char *current_action){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;
    runtime->nametable = nametable;
    runtime->current_action = current_action;
    return runtime;
}
