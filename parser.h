#ifndef _FUNCTIOUS_PARSER_H_
#define _FUNCTIOUS_PARSER_H_

#include "lexer.h"


#define FUNCTIOUS_TERM_TYPE_ERROR       -1
#define FUNCTIOUS_TERM_TYPE_INTEGER      0
#define FUNCTIOUS_TERM_TYPE_NAME         1
#define FUNCTIOUS_TERM_TYPE_STRING       2
#define FUNCTIOUS_TERM_TYPE_UNOP         3
#define FUNCTIOUS_TERM_TYPE_BINOP        4
#define FUNCTIOUS_TERM_TYPE_NIL          5



struct functious_term_t {
    int type; /* FUNCTIOUS_TERM_TYPE_... */
    struct functious_token_t token;
    struct functious_term_t *term1;
    struct functious_term_t *term2;
};

struct functious_parser_t {
    struct functious_lexer_t *lexer;
};



void functious_term_cleanup(struct functious_term_t *term);
const char *functious_term_type_str(int type);
void functious_term_print(struct functious_term_t *term);

struct functious_term_t *functious_term(int type, struct functious_token_t token);
struct functious_term_t *functious_term_integer(struct functious_token_t token);
struct functious_term_t *functious_term_name(struct functious_token_t token);
struct functious_term_t *functious_term_string(struct functious_token_t token);
struct functious_term_t *functious_term_unop(struct functious_token_t token, struct functious_term_t *term1);
struct functious_term_t *functious_term_binop(struct functious_token_t token, struct functious_term_t *term1, struct functious_term_t *term2);
struct functious_term_t *functious_term_nil();

void functious_parser_init(struct functious_parser_t *parser, struct functious_lexer_t *lexer);
struct functious_term_t *functious_parser_get_term(struct functious_parser_t *parser);



#endif