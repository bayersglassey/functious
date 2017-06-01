
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "includes.h"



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


struct action_block_t *make_action_block(struct action_block_t *next){
    struct action_block_t *action_block = malloc(sizeof(*action_block));
    if(action_block == NULL)return NULL;
    memset(action_block->actions, ACTION_NONE, sizeof(*action_block) * ACTION_BLOCK_ACTIONS_LEN);
    action_block->next = next;
    return action_block;
}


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


