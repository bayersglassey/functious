
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#include "string_utils.h"
#include "op.h"
#include "lexer.h"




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



void functious_token_init(struct functious_token_t *token){
    token->type = FUNCTIOUS_TOKEN_TYPE_ERROR;
    token->text = NULL;
    token->op = NULL;
}

void functious_token_cleanup(struct functious_token_t *token){
    free(token->text);
}

const char *functious_token_type_str(int type){
    switch(type){
        case FUNCTIOUS_TOKEN_TYPE_ERROR: return "Error";
        case FUNCTIOUS_TOKEN_TYPE_INTEGER: return "Integer";
        case FUNCTIOUS_TOKEN_TYPE_WHITESPACE: return "Whitespace";
        case FUNCTIOUS_TOKEN_TYPE_NAME: return "Name";
        case FUNCTIOUS_TOKEN_TYPE_STRING: return "String";
        case FUNCTIOUS_TOKEN_TYPE_OP: return "Op";
        case FUNCTIOUS_TOKEN_TYPE_EOF: return "EOF";
        case FUNCTIOUS_TOKEN_TYPE_EOL: return "EOL";
        default: return "Unknown";
    }
}

void functious_token_print(struct functious_token_t *token){
    printf("Token");
    if(token == NULL){
        printf(" NULL");
        return;
    }
    printf(" type=%s", functious_token_type_str(token->type));
    if(token->text != NULL){
        printf(" text=");
        print_escaped(token->text);
    }
    if(token->op != NULL){
        printf(" op=");
        functious_op_print(token->op);
    }
}



void functious_lexer_init(struct functious_lexer_t *lexer, FILE *file){
    lexer->file = file;
    lexer->c = '\0';
    functious_token_init(&lexer->token);
    lexer->op_tree = functious_op_tree_std();
}

void functious_lexer_get_c(struct functious_lexer_t *lexer){
    lexer->c = getc(lexer->file);
}

void functious_lexer_unget_c(struct functious_lexer_t *lexer){
    lexer->c = ungetc(lexer->c, lexer->file);
}

void functious_lexer_get_token(struct functious_lexer_t *lexer){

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
                    case '\\': break;
                    case 'n': c2 = '\n'; break;
                    case 't': c2 = '\t'; break;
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
            struct functious_op_tree_t *new_op_tree = functious_op_tree_scan(op_tree, c);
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

