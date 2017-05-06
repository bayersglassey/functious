
#include <stdlib.h>
#include <stdio.h>

#include "op.h"
#include "lexer.h"
#include "term.h"
#include "parser.h"



struct functious_parser_frame_t *functious_parser_frame(struct functious_parser_frame_t *parent){
    struct functious_parser_frame_t *frame = malloc(sizeof(*frame));
    if(frame == NULL)return NULL;
    frame->parent = parent;
    frame->frame_term = NULL;
    frame->last_term = NULL;
    return frame;
}

void functious_parser_frame_cleanup(struct functious_parser_frame_t *frame){
}

void functious_parser_frame_print(struct functious_parser_frame_t *frame){
    printf("Frame");
    if(frame == NULL){
        printf(" NULL");
        return;
    }
    printf(" frame_term=%p", frame->frame_term);
    printf(" last_term=%p", frame->last_term);
    if(frame->parent != NULL){
        printf(" parent=(");
        functious_parser_frame_print(frame->parent);
        printf(")");
    }
}




int functious_parser_init(struct functious_parser_t *parser){
    parser->frame = functious_parser_frame(NULL);
    if(parser->frame == NULL)return FUNCTIOUS_PARSER_ERROR_MEMORY;
    return FUNCTIOUS_PARSER_ERROR_OK;
}

void functious_parser_cleanup(struct functious_parser_t *parser){
    struct functious_parser_frame_t *frame = parser->frame;
    while(frame != NULL){
        functious_parser_frame_cleanup(frame);
        struct functious_parser_frame_t *next = frame->parent;
        free(frame);
        frame = next;
    }
}

void functious_parser_print(struct functious_parser_t *parser){
    printf("Parser");
    if(parser == NULL){
        printf(" NULL");
        return;
    }

    printf(" term=(");
    functious_term_print(functious_parser_get_term(parser));
    printf(")");

    printf(" frame=(");
    functious_parser_frame_print(parser->frame);
    printf(")");
}

int functious_parser_step(struct functious_parser_t *parser, struct functious_token_t token){

    struct functious_parser_frame_t *frame = parser->frame;
    if(frame == NULL)return FUNCTIOUS_PARSER_ERROR_MEMORY;

    switch(token.type){
        case FUNCTIOUS_TOKEN_TYPE_INTEGER:
        case FUNCTIOUS_TOKEN_TYPE_NAME:
        case FUNCTIOUS_TOKEN_TYPE_STRING: {
            if(frame->last_term != NULL && frame->last_term->subterm_r != NULL)return FUNCTIOUS_PARSER_ERROR_GENERIC;

            struct functious_term_t *new_term = NULL;
            if(token.type == FUNCTIOUS_TOKEN_TYPE_INTEGER){
                new_term = functious_term_integer(token);
            }else if(token.type == FUNCTIOUS_TOKEN_TYPE_NAME){
                new_term = functious_term_name(token);
            }else if(token.type == FUNCTIOUS_TOKEN_TYPE_STRING){
                new_term = functious_term_string(token);
            }

            if(frame->frame_term == NULL)frame->frame_term = new_term;
            if(frame->last_term != NULL)frame->last_term->subterm_r = new_term;
            frame->last_term = new_term;
            break;
        }
        case FUNCTIOUS_TOKEN_TYPE_OP: {
            if(token.c == '('){
                // push frame
            }else{
            }
            break;
        }
        default: break;
    }

    return FUNCTIOUS_PARSER_ERROR_OK;
}

int functious_parser_parse_line(struct functious_parser_t *parser, struct functious_lexer_t *lexer){
    do{
        functious_lexer_get_token(lexer);
        functious_token_print(&lexer->token);
        printf("\n");
        int e = functious_parser_step(parser, lexer->token);
        if(e < 0)return e;
    }while(
        lexer->token.type != FUNCTIOUS_TOKEN_TYPE_ERROR &&
        lexer->token.type != FUNCTIOUS_TOKEN_TYPE_EOF &&
        lexer->token.type != FUNCTIOUS_TOKEN_TYPE_EOL
    );
    return FUNCTIOUS_PARSER_ERROR_OK;
}

struct functious_term_t *functious_parser_get_term(struct functious_parser_t *parser){
    if(parser->frame == NULL)return NULL;
    return parser->frame->frame_term;
}

