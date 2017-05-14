
#include <stdlib.h>
#include <stdio.h>

#include "utils/logger.h"
#include "lexer.h"
#include "op.h"
#include "term.h"


/*

    HOW WE CAN RECURSIVELY FREE TERMS:

    Give them a slot which points to the next one.
    free_term() makes a stack of terms, pushes them onto it as you go.
    Since the slot already exists, we don't need to allocate memory.

*/


#define FUNCTIOUS_LOG_LEVEL 0

const char *functious_term_type_str(int type){
    switch(type){
        case FUNCTIOUS_TERM_TYPE_ERROR: return "Error";
        case FUNCTIOUS_TERM_TYPE_INTEGER: return "Integer";
        case FUNCTIOUS_TERM_TYPE_NAME: return "Name";
        case FUNCTIOUS_TERM_TYPE_STRING: return "String";
        case FUNCTIOUS_TERM_TYPE_UNOP: return "Unop";
        case FUNCTIOUS_TERM_TYPE_BINOP: return "Binop";
        case FUNCTIOUS_TERM_TYPE_NIL: return "NIL";
        default: return "Unknown";
    }
}

void functious_term_print(struct functious_term_t *term){
    FUNCTIOUS_LOG(2, "Printing a term");
    printf("Term");
    if(term == NULL){
        printf(" NULL");
        return;
    }
    printf(" type=%s", functious_term_type_str(term->type));
    printf(" token=(");
    functious_token_print(&term->token);
    printf(")");
    if(term->subterm_l != NULL){
        printf(" subterm_l=(");
        functious_term_print(term->subterm_l);
        printf(")");
    }
    if(term->subterm_r != NULL){
        printf(" subterm_r=(");
        functious_term_print(term->subterm_r);
        printf(")");
    }
}

void functious_term_cleanup(struct functious_term_t *term){
    functious_token_cleanup(&term->token);
}



struct functious_term_t *functious_term(int type){
    FUNCTIOUS_LOG(2, "Creating a term");
    struct functious_term_t *term = malloc(sizeof(*term));
    if(term == NULL)return NULL;
    term->type = type;
    FUNCTIOUS_LOG(2, "Creating a token");
    term->token = functious_token_none();
    FUNCTIOUS_LOG(2, "Done creating a token");
    term->op = NULL;
    term->subterm_l = NULL;
    term->subterm_r = NULL;
    term->next = NULL;
    FUNCTIOUS_LOG(2, "Done creating a term");
    return term;
}


struct functious_term_t *functious_term_integer(){
    return functious_term(FUNCTIOUS_TERM_TYPE_INTEGER);
}
struct functious_term_t *functious_term_name(){
    return functious_term(FUNCTIOUS_TERM_TYPE_NAME);
}
struct functious_term_t *functious_term_string(){
    return functious_term(FUNCTIOUS_TERM_TYPE_STRING);
}
struct functious_term_t *functious_term_unop(struct functious_op_t *op, struct functious_term_t *subterm_r){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_UNOP);
    if(term == NULL)return NULL;
    term->op = op;
    term->subterm_r = subterm_r;
    return term;
}
struct functious_term_t *functious_term_binop(struct functious_op_t *op, struct functious_term_t *subterm_l, struct functious_term_t *subterm_r){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_BINOP);
    if(term == NULL)return NULL;
    term->op = op;
    term->subterm_l = subterm_l;
    term->subterm_r = subterm_r;
    return term;
}
struct functious_term_t *functious_term_nil(){
    return functious_term(FUNCTIOUS_TERM_TYPE_NIL);
}

