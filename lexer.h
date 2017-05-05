#ifndef _FUNCTIOUS_LEXER_H_
#define _FUNCTIOUS_LEXER_H_



#define FUNCTIOUS_TOKEN_TYPE_ERROR       -1
#define FUNCTIOUS_TOKEN_TYPE_INTEGER      0
#define FUNCTIOUS_TOKEN_TYPE_WHITESPACE   1
#define FUNCTIOUS_TOKEN_TYPE_NAME         2
#define FUNCTIOUS_TOKEN_TYPE_STRING       3
#define FUNCTIOUS_TOKEN_TYPE_OP           4
#define FUNCTIOUS_TOKEN_TYPE_EOF          5



struct functious_token_t {
    int type; /* FUNCTIOUS_TOKEN_TYPE_... */
    int c;
    char *text;
    const char *errmsg;
};

struct functious_lexer_t {
    FILE *file;
    int c;
    struct functious_token_t token;
    const char *errmsg;
};



int token_text_buffer_push(char c);
void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file);
void functious_lexer_get_c(struct functious_lexer_t *lexer);
void functious_lexer_get_token(struct functious_lexer_t *lexer);



#endif