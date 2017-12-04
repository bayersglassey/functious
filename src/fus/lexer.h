#ifndef _FUS_LEXER_H_
#define _FUS_LEXER_H_

#include <stdbool.h>


struct fus_stream_t {
    bool is_streaming;
    int row;
    int col;
    const char *s;
};

struct fus_token_t {
    const char *s;
    int s_len;
};


void fus_stream_init(struct fus_stream_t *stream, const char *s);
void fus_token_init(struct fus_token_t *token);

bool isnamechar(char c);

struct fus_token_t fus_stream_get_token(struct fus_stream_t *stream);
int parse_str(const char *code, int code_len, char **s_ptr);
bool check_name(const char *code, int code_len);
int parse_int(const char *code, int code_len, int *i_ptr);


#endif