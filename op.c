
#include <stdlib.h>
#include <stdio.h>

#include "op.h"


struct functious_op_tree_t *functious_op_tree(char c){
    struct functious_op_tree_t *tree = malloc(sizeof(*tree));
    if(tree == NULL)return NULL;
    tree->c = c;
    tree->op = NULL;
    tree->hit = NULL;
    tree->miss = NULL;
    return tree;
}

struct functious_op_tree_t *functious_op_tree_add(const char *s, struct functious_op_t *op){
    return NULL;
}

struct functious_op_t *functious_op_tree_find(struct functious_op_tree_t *tree, const char *s){
    return NULL;
}


