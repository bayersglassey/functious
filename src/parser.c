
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
    frame->section_term = NULL;
    frame->group_term = NULL;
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
    printf(" section_term=%p", frame->section_term);
    printf(" group_term=%p", frame->group_term);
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

    int lprec = functious_token_lprec(&token);
    //int rprec = functious_token_rprec(&token);

    switch(lprec){
        case FUNCTIOUS_OP_PREC_NONE:
            break;

        case FUNCTIOUS_OP_PREC_ATOM: {
            if(frame->frame_term != NULL){
                // Let's check some things before creating new_term
                if(frame->section_term == NULL)return FUNCTIOUS_PARSER_ERROR_GENERIC;
                if(frame->group_term == NULL)return FUNCTIOUS_PARSER_ERROR_GENERIC;
            }

            struct functious_term_t *new_term = NULL;
            if(token.type == FUNCTIOUS_TOKEN_TYPE_INTEGER){
                new_term = functious_term_integer();
                new_term->token = token;
            }else if(token.type == FUNCTIOUS_TOKEN_TYPE_NAME){
                new_term = functious_term_name();
                new_term->token = token;
            }else if(token.type == FUNCTIOUS_TOKEN_TYPE_STRING){
                new_term = functious_term_string();
                new_term->token = token;
            }else if(token.type == FUNCTIOUS_TOKEN_TYPE_OP){
                if(token.op == NULL)return FUNCTIOUS_PARSER_ERROR_GENERIC;
                if(token.op->type == FUNCTIOUS_OP_TYPE_PAREN){
                }else if(token.op->type == FUNCTIOUS_OP_TYPE_OBJ){
                }else if(token.op->type == FUNCTIOUS_OP_TYPE_LIST){
                }else return FUNCTIOUS_PARSER_ERROR_GENERIC;
                new_term = functious_term_string();
                new_term->token = token;
            }

            if(frame->frame_term == NULL){
                frame->frame_term = new_term;
                frame->section_term = new_term;
                frame->group_term = &frame->frame_term;
            }else if(*(frame->group_term) == NULL){
                // Filling in rhs of a lassoc op term
                *(frame->group_term) = new_term;
            }else{
                // Concatenation
                frame->section_term->next = new_term;
                frame->section_term = new_term;
            }

            break;
        }

        case FUNCTIOUS_TOKEN_TYPE_OP: {
            struct functious_op_t *op = token.op;
            if(op == NULL)return FUNCTIOUS_PARSER_ERROR_GENERIC;

            // THIS IS NO GOOD. We need to check for lprec and rprec separately.
            // They should be functions of the token, so we can treat strings the same as object literals on the lhs, etc.
            switch(op->lprec){

                // The following is an rprec check...
                case FUNCTIOUS_OP_PREC_PAREN: {
                    struct functious_parser_frame_t *new_frame = functious_parser_frame(parser->frame);
                    if(new_frame == NULL)return FUNCTIOUS_PARSER_ERROR_MEMORY;
                    parser->frame = new_frame;
                    break;
                }

                // The following is an lprec check...
                case FUNCTIOUS_OP_PREC_ENDPAREN: {
                    // replace NULLs in the frame with nil terms...
                    break;
                }

                default:
                    return FUNCTIOUS_PARSER_ERROR_GENERIC;
            }
        }

        default:
            return FUNCTIOUS_PARSER_ERROR_GENERIC;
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

