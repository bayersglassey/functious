
#include <stdlib.h>
#include <stdio.h>

#include "parser.h"


#define FUNCTIOUS_TERM_TYPE_ERROR   -1
#define FUNCTIOUS_TERM_TYPE_INTEGER  0
#define FUNCTIOUS_TERM_TYPE_NAME         1
#define FUNCTIOUS_TERM_TYPE_STRING   2
#define FUNCTIOUS_TERM_TYPE_UNOP         3
#define FUNCTIOUS_TERM_TYPE_BINOP        4
#define FUNCTIOUS_TERM_TYPE_NIL          5

void functious_term_cleanup(struct functious_term_t *term){
}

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
    printf(" type=%s", functious_term_type_str(term->type));
    printf(" token=(");
    functious_token_print(&term->token);
    printf(")");
    if(term->term1 != NULL){
        printf(" term1=(");
        functious_term_print(term->term1);
        printf(")");
    }
    if(term->term2 != NULL){
        printf(" term2=(");
        functious_term_print(term->term2);
        printf(")");
    }
}

struct functious_term_t *functious_term(int type, struct functious_token_t token){
    struct functious_term_t *term = malloc(sizeof(*term));
    if(term == NULL)return NULL;
    term->type = type;
    term->token = token;
    term->term1 = NULL;
    term->term2 = NULL;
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
struct functious_term_t *functious_term_unop(struct functious_token_t token, struct functious_term_t *term1){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_UNOP, token);
    if(term == NULL)return NULL;
    term->term1 = term1;
    return term;
}
struct functious_term_t *functious_term_binop(struct functious_token_t token, struct functious_term_t *term1, struct functious_term_t *term2){
    struct functious_term_t *term = functious_term(FUNCTIOUS_TERM_TYPE_BINOP, token);
    if(term == NULL)return NULL;
    term->term1 = term1;
    term->term2 = term2;
    return term;
}
struct functious_term_t *functious_term_nil(){
    struct functious_token_t token;
    functious_token_init(&token);
    token.type = FUNCTIOUS_TOKEN_TYPE_WHITESPACE;
    return functious_term(FUNCTIOUS_TERM_TYPE_NIL, token);
}



void functious_parser_init(struct functious_parser_t *parser, struct functious_lexer_t *lexer){
    parser->lexer = lexer;
}

struct functious_term_t *functious_parser_get_term(struct functious_parser_t *parser){
    struct functious_lexer_t *lexer = parser->lexer;

    struct functious_term_t *new_term = NULL;

    while(lexer->token.type == FUNCTIOUS_TOKEN_TYPE_WHITESPACE){
        functious_lexer_get_token(lexer);
    }
    struct functious_token_t token = lexer->token;

    switch(token.type){
        case FUNCTIOUS_TOKEN_TYPE_INTEGER: {
            new_term = functious_term_integer(token);
            functious_lexer_get_token(lexer);
            break;
        }
        case FUNCTIOUS_TOKEN_TYPE_NAME: {
            new_term = functious_term_name(token);
            functious_lexer_get_token(lexer);
            break;
        }
        case FUNCTIOUS_TOKEN_TYPE_STRING: {
            new_term = functious_term_string(token);
            functious_lexer_get_token(lexer);
            break;
        }
        case FUNCTIOUS_TOKEN_TYPE_EOF:
        case FUNCTIOUS_TOKEN_TYPE_OP: {
            new_term = functious_term_string(token);
            functious_lexer_get_token(lexer);
            break;
        }
        default: break;
    }

    return new_term;
}

