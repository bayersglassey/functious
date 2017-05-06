
#include <stdlib.h>
#include <stdio.h>

#include "lexer.h"
#include "op.h"
#include "term.h"


/*

    HOW WE CAN RECURSIVELY FREE TERMS:

    Give them a slot which points to the next one.
    free_term() makes a stack of terms, pushes them onto it as you go.
    Since the slot already exists, we don't need to allocate memory.

*/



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



struct functious_term_t *functious_term(int type, struct functious_token_t token){
    struct functious_term_t *term = malloc(sizeof(*term));
    if(term == NULL)return NULL;
    term->type = type;
    term->token = token;
    term->op = NULL;
    term->subterm_l = NULL;
    term->subterm_r = NULL;
    term->next = NULL;
    return term;
}


struct functious_term_t *functious_term_integer(struct functious_token_t token){
    return functious_term(FUNCTIOUS_TERM_TYPE_INTEGER, token);
}
struct functious_term_t *functious_term_name(struct functious_token_t token){
    return functious_term(FUNCTIOUS_TERM_TYPE_NAME, token);
}
struct functious_term_t *functious_term_string(struct functious_token_t token){
    return functious_term(FUNCTIOUS_TERM_TYPE_STRING, token);
}
struct functious_term_t *functious_term_unop(struct functious_token_t token, struct functious_term_t *subterm_r){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_UNOP, token);
    if(term == NULL)return NULL;
    term->subterm_r = subterm_r;
    return term;
}
struct functious_term_t *functious_term_binop(struct functious_token_t token, struct functious_term_t *subterm_l, struct functious_term_t *subterm_r){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_BINOP, token);
    if(term == NULL)return NULL;
    term->subterm_l = subterm_l;
    term->subterm_r = subterm_r;
    return term;
}
struct functious_term_t *functious_term_nil(){
    struct functious_token_t token;
    functious_token_init(&token);
    token.type = FUNCTIOUS_TOKEN_TYPE_WHITESPACE;
    return functious_term(FUNCTIOUS_TERM_TYPE_NIL, token);
}

