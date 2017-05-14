
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#include "utils/string_utils.h"
#include "op.h"
#include "token.h"



struct functious_token_t functious_token(int type, const char *text){
    struct functious_token_t token;
    token.type = type;
    token.text = NULL;
    if(text != NULL){
        token.text = malloc(sizeof(*token.text) * strlen(text));
        if(token.text != NULL)strcpy(token.text, text);
    }
    token.op = NULL;
    return token;
}

struct functious_token_t functious_token_none(){
    return functious_token(FUNCTIOUS_TOKEN_TYPE_NONE, NULL);
}

struct functious_token_t functious_token_op(struct functious_op_t *op){
    struct functious_token_t token = functious_token(FUNCTIOUS_TOKEN_TYPE_OP, NULL);
    token.op = op;
    return token;
}

void functious_token_init(struct functious_token_t *token){
    token->type = FUNCTIOUS_TOKEN_TYPE_NONE;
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

int functious_token_lprec(struct functious_token_t *token){
    if(token == NULL)return FUNCTIOUS_OP_PREC_ERROR;
    switch(token->type){
        case FUNCTIOUS_TOKEN_TYPE_WHITESPACE:
        case FUNCTIOUS_TOKEN_TYPE_EOF:
        case FUNCTIOUS_TOKEN_TYPE_EOL:
            return FUNCTIOUS_OP_PREC_NONE;
        case FUNCTIOUS_TOKEN_TYPE_INTEGER:
        case FUNCTIOUS_TOKEN_TYPE_NAME:
        case FUNCTIOUS_TOKEN_TYPE_STRING:
            return FUNCTIOUS_OP_PREC_ATOM;
        case FUNCTIOUS_TOKEN_TYPE_OP: {
            if(token->op == NULL)return FUNCTIOUS_TOKEN_TYPE_ERROR;
            switch(token->op->type){
                case FUNCTIOUS_OP_TYPE_PAREN:
                case FUNCTIOUS_OP_TYPE_OBJ:
                case FUNCTIOUS_OP_TYPE_LIST:
                    return FUNCTIOUS_OP_PREC_ATOM;
                case FUNCTIOUS_OP_TYPE_ENDPAREN:
                    return FUNCTIOUS_OP_PREC_ENDPAREN;
                case FUNCTIOUS_OP_TYPE_LAMBDA:
                case FUNCTIOUS_OP_TYPE_ASSIGN:
                    return FUNCTIOUS_OP_PREC_HI;
                case FUNCTIOUS_OP_TYPE_DOT:
                case FUNCTIOUS_OP_TYPE_APPLY:
                case FUNCTIOUS_OP_TYPE_REVAPPLY:
                    return FUNCTIOUS_OP_PREC_LO;
                default: break;
            }
            break;
        }
        default: break;
    }
    return FUNCTIOUS_OP_PREC_ERROR;
}

int functious_token_rprec(struct functious_token_t *token){
    if(token == NULL)return FUNCTIOUS_OP_PREC_ERROR;
    switch(token->type){
        case FUNCTIOUS_TOKEN_TYPE_WHITESPACE:
        case FUNCTIOUS_TOKEN_TYPE_EOF:
        case FUNCTIOUS_TOKEN_TYPE_EOL:
            return FUNCTIOUS_OP_PREC_NONE;
        case FUNCTIOUS_TOKEN_TYPE_INTEGER:
        case FUNCTIOUS_TOKEN_TYPE_NAME:
        case FUNCTIOUS_TOKEN_TYPE_STRING:
            return FUNCTIOUS_OP_PREC_ATOM;
        case FUNCTIOUS_TOKEN_TYPE_OP: {
            if(token->op == NULL)return FUNCTIOUS_TOKEN_TYPE_ERROR;
            switch(token->op->type){
                case FUNCTIOUS_OP_TYPE_PAREN:
                    return FUNCTIOUS_OP_PREC_PAREN;
                case FUNCTIOUS_OP_TYPE_OBJ:
                case FUNCTIOUS_OP_TYPE_LIST:
                case FUNCTIOUS_OP_TYPE_ENDPAREN:
                    return FUNCTIOUS_OP_PREC_ATOM;
                case FUNCTIOUS_OP_TYPE_LAMBDA:
                case FUNCTIOUS_OP_TYPE_ASSIGN:
                    return FUNCTIOUS_OP_PREC_LO;
                case FUNCTIOUS_OP_TYPE_DOT:
                case FUNCTIOUS_OP_TYPE_APPLY:
                case FUNCTIOUS_OP_TYPE_REVAPPLY:
                    return FUNCTIOUS_OP_PREC_HI;
                default: break;
            }
            break;
        }
        default: break;
    }
    return FUNCTIOUS_OP_PREC_ERROR;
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


