#ifndef _FUNCTIOUS_PARSER_H_
#define _FUNCTIOUS_PARSER_H_

#include "lexer.h"
#include "term.h"


#define FUNCTIOUS_PARSER_ERROR_OK        0
#define FUNCTIOUS_PARSER_ERROR_GENERIC  -1
#define FUNCTIOUS_PARSER_ERROR_MEMORY   -2


struct functious_parser_t {
    struct functious_parser_frame_t *frame;
};

struct functious_parser_frame_t {
    struct functious_parser_frame_t *parent;
    struct functious_term_t *frame_term;
    struct functious_term_t *section_term;
    struct functious_term_t **group_term;
};


struct functious_parser_frame_t *functious_parser_frame(struct functious_parser_frame_t *parent);
void functious_parser_frame_cleanup(struct functious_parser_frame_t *frame);
void functious_parser_frame_print(struct functious_parser_frame_t *frame);


int functious_parser_init(struct functious_parser_t *parser);
void functious_parser_cleanup(struct functious_parser_t *parser);
void functious_parser_print(struct functious_parser_t *parser);
int functious_parser_step(struct functious_parser_t *parser, struct functious_token_t token);
int functious_parser_parse_line(struct functious_parser_t *parser, struct functious_lexer_t *lexer);
struct functious_term_t *functious_parser_get_term(struct functious_parser_t *parser);

#endif