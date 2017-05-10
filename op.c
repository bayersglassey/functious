
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#include "logger.h"
#include "op.h"


#define FUNCTIOUS_LOG_LEVEL 4


const char *functious_op_type_str(int type){
    switch(type){
        case FUNCTIOUS_OP_TYPE_ERROR: return "Error";
        case FUNCTIOUS_OP_TYPE_PAREN: return "Paren";
        case FUNCTIOUS_OP_TYPE_ENDPAREN: return "EndParen";
        case FUNCTIOUS_OP_TYPE_DOT: return "Dot";
        case FUNCTIOUS_OP_TYPE_APPLY: return "Apply";
        case FUNCTIOUS_OP_TYPE_REVAPPLY: return "RevApply";
        case FUNCTIOUS_OP_TYPE_LAMBDA: return "Lambda";
        case FUNCTIOUS_OP_TYPE_OBJ: return "Obj";
        case FUNCTIOUS_OP_TYPE_ASSIGN: return "Assign";
        default: return "Unknown";
    }
}

const char *functious_op_prec_str(int prec){
    switch(prec){
        case FUNCTIOUS_OP_PREC_ATOM: return "Atom";
        case FUNCTIOUS_OP_PREC_PAREN: return "Paren";
        case FUNCTIOUS_OP_PREC_ENDPAREN: return "EndParen";
        case FUNCTIOUS_OP_PREC_HI: return "Hi";
        case FUNCTIOUS_OP_PREC_LO: return "Lo";
        default: return "Unknown";
    }
}

struct functious_op_t *functious_op(const char *sym, int type, int lprec, int rprec){
    FUNCTIOUS_LOG(1, "Making an op");
    struct functious_op_t *op = malloc(sizeof(*op));
    if(op == NULL)return NULL;
    op->sym = sym;
    op->type = type;
    op->lprec = lprec;
    op->rprec = rprec;
    return op;
}

void functious_op_print(struct functious_op_t *op){
    printf("Op");
    if(op == NULL){
        printf(" NULL");
       return;
    }
    printf(" sym=\"%s\"", op->sym);
    printf(" type=%s", functious_op_type_str(op->type));
    printf(" lprec=%s", functious_op_prec_str(op->lprec));
    printf(" rprec=%s", functious_op_prec_str(op->rprec));
}




struct functious_op_tree_t *functious_op_tree(char c){
    FUNCTIOUS_LOG(1, "Making an op tree");
    struct functious_op_tree_t *tree = malloc(sizeof(*tree));
    if(tree == NULL)return NULL;
    tree->c = c;
    tree->op = NULL;
    tree->hit = NULL;
    tree->miss = NULL;
    return tree;
}

void functious_op_tree_print(struct functious_op_tree_t *tree){
    printf("Tree(");
    while(tree != NULL){
        if(tree->op != NULL){
            printf("*");
        }
        printf("'%c'", tree->c);
        if(tree->hit != NULL){
            printf("->");
            functious_op_tree_print(tree->hit);
        }
        if(tree->miss != NULL){
            printf(" ");
        }
        tree = tree->miss;
    }
    printf(")");
}

int functious_op_tree_add(struct functious_op_tree_t **tree, struct functious_op_t *op){
    const char *s = op->sym;

    while(*s != '\0'){
        if((*tree) == NULL){
            (*tree) = functious_op_tree(*s);
            if((*tree) == NULL)goto err;
        }

        if((*tree)->c == *s){
            tree = &(*tree)->hit;
            s++;
        }else{
            tree = &(*tree)->miss;
        }
    }

    (*tree)->op = op;
    return 0;

err:
    return -1;
}

struct functious_op_tree_t *functious_op_tree_scan(struct functious_op_tree_t *tree, char c){
    while(tree != NULL){
        if(tree->c == c)return tree->hit;
        tree = tree->miss;
    }
    return NULL;
}

struct functious_op_tree_t *functious_op_tree_std(){
    FUNCTIOUS_LOG(1, "Generating the standard op tree");
    struct functious_op_tree_t *tree = NULL;
    int e;

    e = functious_op_tree_add(&tree,
        functious_op("(",
            FUNCTIOUS_OP_TYPE_PAREN,
            FUNCTIOUS_OP_PREC_ATOM,
            FUNCTIOUS_OP_PREC_PAREN
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op(")",
            FUNCTIOUS_OP_TYPE_ENDPAREN,
            FUNCTIOUS_OP_PREC_PAREN,
            FUNCTIOUS_OP_PREC_ATOM
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op(".",
            FUNCTIOUS_OP_TYPE_DOT,
            FUNCTIOUS_OP_PREC_LO,
            FUNCTIOUS_OP_PREC_LO
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op("@",
            FUNCTIOUS_OP_TYPE_APPLY,
            FUNCTIOUS_OP_PREC_LO,
            FUNCTIOUS_OP_PREC_LO
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op("@@",
            FUNCTIOUS_OP_TYPE_REVAPPLY,
            FUNCTIOUS_OP_PREC_LO,
            FUNCTIOUS_OP_PREC_LO
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op("->",
            FUNCTIOUS_OP_TYPE_LAMBDA,
            FUNCTIOUS_OP_PREC_HI,
            FUNCTIOUS_OP_PREC_HI
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op("$",
            FUNCTIOUS_OP_TYPE_OBJ,
            FUNCTIOUS_OP_PREC_ATOM,
            FUNCTIOUS_OP_PREC_HI
        )
    ); if(e < 0)goto err;

    e = functious_op_tree_add(&tree,
        functious_op("=",
            FUNCTIOUS_OP_TYPE_ASSIGN,
            FUNCTIOUS_OP_PREC_HI,
            FUNCTIOUS_OP_PREC_HI
        )
    ); if(e < 0)goto err;

    return tree;

err:
    printf("Error %i: Memory error!\n", e);
    return NULL;
}

