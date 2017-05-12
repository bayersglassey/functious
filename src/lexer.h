#ifndef _FUNCTIOUS_LEXER_H_
#define _FUNCTIOUS_LEXER_H_


#include "op.h"
#include "token.h"


struct functious_lexer_t {
    FILE *file;
    const char *strbuf;
    const char *strbuf_start;
    size_t strbuf_len;
    int c;
    struct functious_token_t token;
    struct functious_op_tree_t *op_tree;
};


void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file, const char *strbuf);
void functious_lexer_get_c(struct functious_lexer_t *lexer);
void functious_lexer_unget_c(struct functious_lexer_t *lexer);
void functious_lexer_get_token(struct functious_lexer_t *lexer);



#endif