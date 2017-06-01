
#include "includes.h"




/*******************
 * LAMBDA_TEMPLATE *
 *******************/

#if INTERFACE
    struct lambda_template_t {
        const struct action_block_t *action_block;
        const char *action;
        int upvals_len;
        int *upvals;
        int vars_len;
        struct lambda_template_t *next;
    };
#endif



/*************
 * NAMETABLE *
 *************/

#if INTERFACE
    struct nametable_node_t {
        char c;
        int sym_i;
        char *sym_name;
        struct nametable_node_t *hit;
        struct nametable_node_t *miss;
    };

    struct nametable_t {
        struct nametable_node_t *nodes;
        int syms_len;
        const char **sym_names;
    };
#endif

struct nametable_node_t *make_nametable_node(char c){
    struct nametable_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->c = c;
    node->sym_i = -1;
    node->sym_name = NULL;
    node->hit = NULL;
    node->miss = NULL;
    return node;
}

struct nametable_t *make_nametable(){
    struct nametable_t *nametable = malloc(sizeof(*nametable));
    if(nametable == NULL)return NULL;
    nametable->nodes = NULL;
    nametable->syms_len = 0;
    nametable->sym_names = NULL;
    return nametable;
}




/*********
 * TOKEN *
 *********/

#if INTERFACE
    struct token_t {
        const char *code;
        int code_len;
    };
#endif



/**********************
 * FUNCTIOUS_COMPILER *
 **********************/

#if INTERFACE
    struct functious_compiler_t {
        const char *code;
        struct nametable_t *nametable;
        struct lambda_template_t *lambda_templates;
        struct action_block_t *action_blocks;
        struct action_block_t *current_action_block;
        char *current_action;
    };
#endif

struct functious_compiler_t *make_functious_compiler(){
    struct functious_compiler_t *compiler = malloc(sizeof(*compiler));
    if(compiler == NULL)return NULL;
    struct action_block_t *action_block = make_action_block(NULL);
    if(action_block == NULL)return NULL;
    compiler->code = NULL;
    compiler->nametable = make_nametable();
    compiler->lambda_templates = NULL;
    compiler->action_blocks = action_block;
    compiler->current_action_block = action_block;
    compiler->current_action = action_block->actions;
    return compiler;
}

int functious_compiler_compile(struct functious_compiler_t *compiler, const char *code){
    compiler->code = code;
    return 0;
}


