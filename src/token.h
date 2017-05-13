#ifndef _FUNCTIOUS_TOKEN_H_
#define _FUNCTIOUS_TOKEN_H_


#include "op.h"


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


struct functious_token_t functious_token(int type, const char *text);
struct functious_token_t functious_token_op(struct functious_op_t *op);

void functious_token_init(struct functious_token_t *token);
void functious_token_cleanup(struct functious_token_t *token);
const char *functious_token_type_str(int type);
int functious_token_lprec(struct functious_token_t *token);
int functious_token_rprec(struct functious_token_t *token);
void functious_token_print(struct functious_token_t *token);


#endif