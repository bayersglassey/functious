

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
    printf(" type=%s", functious_term_type_str(term.type));
    printf(" token=(");
    functious_token_print(term->token);
    printf(")");
}

struct functious_term_t *functious_term(type, token){
    struct functious_term_t *term = malloc(sizeof(*term));
    if(term == NULL)return NULL;
    term->type = type;
    term->token = token;
}
struct functious_term_t *functious_term_integer(token){
    return functious_term(FUNCTIOUS_TERM_TYPE_INTEGER, token);
}
struct functious_term_t *functious_term_name(token){
    return functious_term(FUNCTIOUS_TERM_TYPE_NAME, token);
}
struct functious_term_t *functious_term_string(token){
    return functious_term(FUNCTIOUS_TERM_TYPE_STRING, token);
}
struct functious_term_t *functious_term_nil(){
    struct functious_token_t token;
    token->type = FUNCTIOUS_TOKEN_TYPE_WHITESPACE;
    token->c = '\0';
    token->text = NULL;
    return functious_term(FUNCTIOUS_TERM_TYPE_NIL, token);
}



void functious_parser_init(struct functious_parser_t *parser, struct functious_lexer_t *lexer){
    parser->lexer = lexer;
}

struct functious_term_t *functious_parser_get_term(struct functious_parser_t *parser){

    struct functious_term_t *new_term = NULL;

    token = parser->lexer->token;

    switch(token.type){
        case FUNCTIOUS_TOKEN_TYPE_INTEGER: {
            new_term = functious_term_integer(token);
            break;
        }
        default: break;
    }
    return NULL;
}

