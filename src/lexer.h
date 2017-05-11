#ifndef _FUNCTIOUS_LEXER_H_
#define _FUNCTIOUS_LEXER_H_



#define FUNCTIOUS_TOKEN_TYPE_ERROR       -1
#define FUNCTIOUS_TOKEN_TYPE_INTEGER      0
#define FUNCTIOUS_TOKEN_TYPE_WHITESPACE   1
#define FUNCTIOUS_TOKEN_TYPE_NAME         2
#define FUNCTIOUS_TOKEN_TYPE_STRING       3
#define FUNCTIOUS_TOKEN_TYPE_OP           4
#define FUNCTIOUS_TOKEN_TYPE_EOF          5
#define FUNCTIOUS_TOKEN_TYPE_EOL          6



struct functious_token_t {
    int type; /* FUNCTIOUS_TOKEN_TYPE_... */
    char *text;
    struct functious_op_t *op;
};

struct functious_lexer_t {
    FILE *file;
    const char *strbuf;
    const char *strbuf_start;
    size_t strbuf_len;
    int c;
    struct functious_token_t token;
    struct functious_op_tree_t *op_tree;
};



void functious_token_init(struct functious_token_t *token);
void functious_token_cleanup(struct functious_token_t *token);
const char *functious_token_type_str(int type);
int functious_token_lprec(struct functious_token_t *token);
int functious_token_rprec(struct functious_token_t *token);
void functious_token_print(struct functious_token_t *token);

void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file, const char *strbuf);
void functious_lexer_get_c(struct functious_lexer_t *lexer);
void functious_lexer_unget_c(struct functious_lexer_t *lexer);
void functious_lexer_get_token(struct functious_lexer_t *lexer);



#endif