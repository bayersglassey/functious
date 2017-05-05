
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#include "lexer.h"




#define TOKEN_TEXT_BUFFER_SIZE 64
#define TOKEN_TEXT_CHUNK_SIZE 64
char token_text_buffer[TOKEN_TEXT_BUFFER_SIZE];
int token_text_buffer_pos;
int token_text_size;
char *token_text;


int token_text_buffer_push(char c){
    if(token_text_buffer_pos >= TOKEN_TEXT_BUFFER_SIZE){
        int new_token_text_size = token_text_size + TOKEN_TEXT_CHUNK_SIZE;
        char *new_token_text = realloc(token_text, sizeof(char) * new_token_text_size);
        if(new_token_text == NULL)return -1;
        token_text = new_token_text;
        memcpy(token_text + token_text_size, token_text_buffer, TOKEN_TEXT_BUFFER_SIZE);
        token_text_buffer_pos = 0;
    }
    return 0;
}


void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file){
    lexer->file = file;
    functious_lexer_get_c(lexer);
    functious_lexer_get_token(lexer);
}

void functious_lexer_get_c(struct functious_lexer_t *lexer){
    lexer->c = getc(lexer->file);
}

void functious_lexer_get_token(struct functious_lexer_t *lexer){

    char c;

    lexer->token.type = FUNCTIOUS_TOKEN_TYPE_ERROR;
    lexer->token.c = EOF;
    lexer->token.text = NULL;

    token_text = NULL;
    token_text_size = 0;
    token_text_buffer_pos = 0;

    functious_lexer_get_c(lexer);
    c = lexer->c;

    if(c == EOF){
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_EOF;
    }else if(isspace(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(isspace(lexer->c));
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_WHITESPACE;
    }else if(isdigit(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(isdigit(lexer->c));
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_INTEGER;
    }else if(c == '_' || isalpha(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(c == '_' || isalnum(lexer->c));
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_NAME;
    }else if(c == '"'){
        do{
            if(lexer->c == '\\'){
                functious_lexer_get_c(lexer);
                char c2 = lexer->c;
                switch(c2){
                    case '\\': break;
                    case 'n': c2 = '\n'; break;
                    case 't': c2 = '\t'; break;
                    default: goto err;
                }
            }
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(isgraph(c));
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_STRING;
    }else if(isgraph(c)){
        functious_lexer_get_c(lexer);
        lexer->token.c = c;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_OP;
    }else{
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_ERROR;
        lexer->token.c = c;
    }

    if(token_text_buffer_pos > 0){
        if(token_text_buffer_push('\0') < 0)goto err;

        int new_token_text_size = token_text_size + token_text_buffer_pos;
        char *new_token_text = realloc(token_text, sizeof(char) * new_token_text_size);
        if(new_token_text == NULL)goto err;
        token_text = new_token_text;
        memcpy(token_text + token_text_size, token_text_buffer, token_text_buffer_pos);
    }

    lexer->token.text = token_text;
    return;

err:
    free(token_text);
}

void functious_token_print(struct functious_token_t *token){
    printf("Token");
    printf(" type: %i", token.type);
    if(isgraph(token.c))printf(" c: %c", token.c);
    if(token->text != NULL)printf(" text: %s", token.text);
    printf("\n");
}
