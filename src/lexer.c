
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#include "utils/string_utils.h"
#include "utils/logger.h"
#include "op.h"
#include "token.h"
#include "lexer.h"


#define FUNCTIOUS_LOG_LEVEL 0



void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file, const char *strbuf){
    FUNCTIOUS_LOG(2, "Initializing");
    lexer->file = file;
    lexer->strbuf = strbuf;
    lexer->strbuf_start = strbuf;
    lexer->strbuf_len = 0;
    if(strbuf != NULL)lexer->strbuf_len = strlen(strbuf);
    lexer->c = '\0';
    functious_token_init(&lexer->token);
    lexer->op_tree = functious_op_tree_std();
    FUNCTIOUS_LOG(2, "Done initializing");
}

void functious_lexer_get_c(struct functious_lexer_t *lexer){
    static const int log_level = 4;
    FUNCTIOUS_LOG(log_level, "Getting");
    if(lexer->strbuf != NULL){
        FUNCTIOUS_LOG(log_level, "From strbuf");
        if(lexer->strbuf >= lexer->strbuf_start + lexer->strbuf_len){
            lexer->c = EOF;
        }else{
            lexer->c = lexer->strbuf[0];
        }
        lexer->strbuf++;
    }else if(lexer->file != NULL){
        FUNCTIOUS_LOG(log_level, "From file");
        lexer->c = getc(lexer->file);
    }else{
        FUNCTIOUS_LOG(log_level, "From nothing");
        lexer->c = '\0';
    }
    FUNCTIOUS_LOG(log_level, "Got '%c'", makeprint(lexer->c));
}

void functious_lexer_unget_c(struct functious_lexer_t *lexer){
    static const int log_level = 4;
    FUNCTIOUS_LOG(log_level, "Ungetting");
    // NOTE: If you do this more than once, it may go badly for you
    if(lexer->strbuf != NULL){
        FUNCTIOUS_LOG(log_level, "From strbuf");
        lexer->strbuf--;
        if(lexer->strbuf < lexer->strbuf_start){
            lexer->c = EOF;
        }else{
            lexer->c = lexer->strbuf[0];
        }
    }else if(lexer->file != NULL){
        FUNCTIOUS_LOG(log_level, "From file");
        lexer->c = ungetc(lexer->c, lexer->file);
    }else{
        FUNCTIOUS_LOG(log_level, "From nothing");
    }
    FUNCTIOUS_LOG(log_level, "Ungot '%c'", makeprint(lexer->c));
}




// Local variables & functions used by functious_lexer_get_token:

#define TOKEN_TEXT_BUFFER_SIZE 64
char token_text_buffer[TOKEN_TEXT_BUFFER_SIZE];
int token_text_buffer_pos;
int token_text_size;
char *token_text;


int token_text_push_from_buffer(){
    int chunk_size = token_text_buffer_pos;
    int new_token_text_size = token_text_size + chunk_size;
    char *new_token_text = realloc(token_text, sizeof(char) * new_token_text_size);
    if(new_token_text == NULL)return -1;
    memcpy(new_token_text + token_text_size, token_text_buffer, chunk_size);
    token_text = new_token_text;
    token_text_size = new_token_text_size;
    token_text_buffer_pos = 0;
    return 0;
}

int token_text_buffer_push(char c){
    if(token_text_buffer_pos >= TOKEN_TEXT_BUFFER_SIZE){
        if(token_text_push_from_buffer() < 0)return -1;
    }
    token_text_buffer[token_text_buffer_pos] = c;
    token_text_buffer_pos++;
    return 0;
}


void functious_lexer_get_token(struct functious_lexer_t *lexer){
    FUNCTIOUS_LOG(3, "LEXER GETTING TOKEN");

    functious_lexer_get_c(lexer);
    functious_token_init(&lexer->token);

    token_text = NULL;
    token_text_size = 0;
    token_text_buffer_pos = 0;


    char c = lexer->c;

    if(c == EOF){
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_EOF;
    }else if(c == '\n'){
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_EOL;
    }else if(isspace(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(lexer->c != '\n' && isspace(lexer->c));
        functious_lexer_unget_c(lexer);
        if(token_text_buffer_push('\0') < 0)goto err;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_WHITESPACE;
    }else if(isdigit(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(isdigit(lexer->c));
        functious_lexer_unget_c(lexer);
        if(token_text_buffer_push('\0') < 0)goto err;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_INTEGER;
    }else if(c == '_' || isalpha(c)){
        do{
            if(token_text_buffer_push(lexer->c) < 0)goto err;
            functious_lexer_get_c(lexer);
        }while(lexer->c == '_' || isalnum(lexer->c));
        functious_lexer_unget_c(lexer);
        if(token_text_buffer_push('\0') < 0)goto err;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_NAME;
    }else if(c == '"'){
        functious_lexer_get_c(lexer);
        while(lexer->c != '"'){
            if(!isprint(lexer->c))goto err;
            char c2 = lexer->c;
            if(c2 == '\\'){
                functious_lexer_get_c(lexer);
                c2 = lexer->c;
                switch(c2){
                    case '\"': break;
                    case '\\': break;
                    case 'n': c2 = '\n'; break;
                    default: goto err;
                }
            }
            if(token_text_buffer_push(c2) < 0)goto err;
            functious_lexer_get_c(lexer);
        }
        if(token_text_buffer_push('\0') < 0)goto err;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_STRING;
    }else if(isprint(c)){
        // NOTE: The following algorithm will only work if only 1 lookahead is ever needed.
        // Otherwise, if e.g. we have these ops in the tree: "-" and "----",
        // and then we try to parse "---*", then when we get to '*' and realize we
        // need to go back, we need to unget two '-'. But ungetc() isn't guaranteed
        // to work for more than 1 character. You see?
        struct functious_op_tree_t *op_tree = lexer->op_tree;
        while(op_tree != NULL){
            struct functious_op_tree_t *new_op_tree = functious_op_tree_scan(op_tree, lexer->c);
            if(new_op_tree == NULL){
                // No match for this character, so put it back:
                functious_lexer_unget_c(lexer);
                break;
            }
            functious_lexer_get_c(lexer);
            op_tree = new_op_tree;
        }
        if(op_tree == NULL || op_tree->op == NULL)goto err;
        lexer->token.op = op_tree->op;
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_OP;
    }else{
        lexer->token.type = FUNCTIOUS_TOKEN_TYPE_ERROR;
    }

    if(token_text_buffer_pos > 0){
        if(token_text_push_from_buffer() < 0)goto err;
    }

    lexer->token.text = token_text;
    return;

err:
    free(token_text);
}

