
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "lexer.h"


void fus_stream_init(struct fus_stream_t *stream, const char *s){
    stream->row = 0;
    stream->col = 0;
    stream->s = s;
    stream->is_empty = s == NULL;
}

void fus_token_init(struct fus_token_t *token){
    token->s = NULL;
    token->s_len = 0;
}

bool isnamechar(char c){
    return c == '_' || isalpha(c);
}

const char *fus_stream_eat_whitespace(struct fus_stream_t *stream){
    const char *code = stream->s;

    // COMMENT_TOKENS == 1: each comment becomes a token
    // COMMENT_TOKENS == 0: comments are thrown away entirely
    #define COMMENT_TOKENS 1

    while(1){
        char c;

        /* eat whitespace */
        while(c = *code, c != '\0' && isspace(c)){
            if(c == '\n'){
                stream->row++;
                stream->col = 0;
            }else{
                stream->col++;
            }
            code++;
        }

        #if COMMENT_TOKENS
            /* anything that's not whitespace becomes a token */
            break;
        #else
            /* treat comments like just more whitespace */
            if(c == '#'){
                while(c = *code, c != '\0' && c != '\n'){
                    /* we skipped the '\n' so that we can just do stream->col++ */
                    code++;
                    stream->col++;
                }
            }else{
                break;
            }
        #endif
    }

    return code;
}

struct fus_token_t fus_stream_get_token(struct fus_stream_t *stream){
    struct fus_token_t token;

    if(stream->is_empty){
        token.s = ""; /* not sure if NULL would break anything */
        token.s_len = 0;
        return token;
    }

    const char *code = fus_stream_eat_whitespace(stream);
    int code_maxlen = strlen(code);
    int code_len = 0;
    char c = *code;

    if(c == '\0'){
        // End of string: do nothing.
        // In other words, calling get_token() when the input is empty
        // generates empty tokens of length 0.
    }
    #if COMMENT_TOKENS
        else if(c == '#'){
            while(c = code[code_len], c != '\0' && c != '\n'){
                code_len++;
                stream->col++;
            }
        }
    #endif
    else if(c == '"'){
        /* parse string literal */
        code_len++;
        stream->col++;
        while(1){
            if(code[code_len] == '\\'){
                code_len++;
                stream->col++;
                if(code[code_len] != '\0'){
                    code_len++;
                stream->col++;
                }
                continue;
            }
            if(code[code_len] == '\0')break;
            if(code[code_len] == '"'){
                code_len++;
                stream->col++;
                break;
            }
            code_len++;
            stream->col++;
        }
    }else{
        // close parens can start a token
        if(strchr(")]}", c) != NULL){
            code_len++;
            stream->col++;
        }

        while(1){
            c = code[code_len];
            if(c == '\0')break;
            if(!isgraph(c))break;

            // close parens end a token, and are not included in it
            if(strchr(")]}", c) != NULL)break;

            // open parens are included in token, but also end it
            if(strchr("([{", c) != NULL){
                code_len++;
                stream->col++;
                break;
            }

            code_len++;
            stream->col++;
        }
    }

    if(code_len == 0){
        stream->s = NULL;
        stream->is_empty = true;
        token.s = ""; /* not sure if NULL would break anything */
        token.s_len = 0;
        return token;
    }else{
        stream->s = code + code_len;
        token.s = code;
        token.s_len = code_len;
        return token;
    }
}

int parse_int(const char *code, int code_len, int *i_ptr){
    bool neg = false;
    int n = 0;
    int code_i = 0;
    if(code_len == 0)return 2;

    if(code[0] == '-'){
        neg = true;
        code_i++;
    }else if(code[0] == '+'){
        code_i++;
    }

    for(; code_i < code_len; code_i++){
        char c = code[code_i];
        if(!isdigit(c))return 2;
        n = n * 10 + (c - '0');
    }

    if(neg)n = -n;

    *i_ptr = n;
    return 0;
}

bool check_name(const char *code, int code_len){
    int code_i;
    if(code_len == 0)return 1;
    for(code_i = 0; code_i < code_len; code_i++){
        char c = code[code_i];
        if(!(
            c == '_' ||
            isdigit(c) ||
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z')
        ))return false;
    }
    return true;
}

int parse_str(const char *code, int code_len, char **s_ptr){

    /* Check for quotes at start and end, then ignore them */
    if(code_len < 2 || code[code_len-1] != '"'){
        *s_ptr = NULL;
        return 0;
    }else{
        code += 1;
        code_len -= 2;
    }

    char *s0 = malloc(code_len+1);
    if(s0 == NULL)return 1;
    char *s = s0;
    int code_i;
    for(code_i = 0; code_i < code_len; code_i++){
        char c = code[code_i];
        if(c=='\\'){
            code_i++;
            char c2 = code[code_i];
            // We only support \n and \t for now.
            // If we start supporting more stuff, we have to make sure it all gets output properly too.
            if(c2 == 'n')*s = '\n';
            else if(c2 == 't')*s = '\t';
            else *s = c2;
        }else{
            *s = c;
        }
        s++;
    }
    *s = '\0';
    *s_ptr = s0;
    return 0;
}
