
#include <string.h>

#include "utils/tester.h"
#include "utils/string_utils.h"
#include "token.h"
#include "lexer.h"
#include "test_lexer.h"

struct test_token_t {
    int type;
    const char *text;
};

int functious_test_lexer(){

    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, NULL,
        "_n_A_m_E_\n"
        "123abc123"
        "\"This is a string\""
        "\"Strings support these escape characters: \\\\ \\\" \\n \""
        "()=:.'$@@@"
        "  "
    );

    static const int test_tokens_len = 19;
    struct test_token_t test_tokens[] = {
        {FUNCTIOUS_TOKEN_TYPE_NAME, "_n_A_m_E_"},
        {FUNCTIOUS_TOKEN_TYPE_EOL, NULL},
        {FUNCTIOUS_TOKEN_TYPE_INTEGER, "123"},
        {FUNCTIOUS_TOKEN_TYPE_NAME, "abc123"},
        {FUNCTIOUS_TOKEN_TYPE_STRING, "This is a string"},
        {FUNCTIOUS_TOKEN_TYPE_STRING, "Strings support these escape characters: \\ \" \n "},
        {FUNCTIOUS_TOKEN_TYPE_OP, "("},
        {FUNCTIOUS_TOKEN_TYPE_OP, ")"},
        {FUNCTIOUS_TOKEN_TYPE_OP, "="},
        {FUNCTIOUS_TOKEN_TYPE_OP, ":"},
        {FUNCTIOUS_TOKEN_TYPE_OP, "."},
        {FUNCTIOUS_TOKEN_TYPE_OP, "'"},
        {FUNCTIOUS_TOKEN_TYPE_OP, "$"},
        {FUNCTIOUS_TOKEN_TYPE_OP, "@@"},
        {FUNCTIOUS_TOKEN_TYPE_OP, "@"},
        {FUNCTIOUS_TOKEN_TYPE_WHITESPACE, "  "},
        {FUNCTIOUS_TOKEN_TYPE_EOF, NULL},
        {FUNCTIOUS_TOKEN_TYPE_EOF, NULL},
        {FUNCTIOUS_TOKEN_TYPE_EOF, NULL}
    };

    int test_token_i;
    for(test_token_i = 0; test_token_i < test_tokens_len; test_token_i++){
        struct test_token_t test_token = test_tokens[test_token_i];
        functious_lexer_get_token(&lexer);
        FUNCTIOUS_TEST_ASSERT(
            lexer.token.type == test_token.type,
            "#%i: Got wrong token type \"%s\", expected \"%s\"",
            test_token_i,
            functious_token_type_str(lexer.token.type),
            functious_token_type_str(test_token.type)
        );
        if(lexer.token.type == FUNCTIOUS_TOKEN_TYPE_OP){
            FUNCTIOUS_TEST_ASSERT(
                strcmp(string_or_NULL(lexer.token.op->sym), string_or_NULL(test_token.text)) == 0,
                "#%i: Got wrong token op \"%s\", expected \"%s\"",
                test_token_i,
                string_or_NULL(lexer.token.op->sym),
                string_or_NULL(test_token.text)
            );
        }else{
            FUNCTIOUS_TEST_ASSERT(
                strcmp(string_or_NULL(lexer.token.text), string_or_NULL(test_token.text)) == 0,
                "#%i: Got wrong token text \"%s\", expected \"%s\"",
                test_token_i,
                string_or_NULL(lexer.token.text),
                string_or_NULL(test_token.text)
            );
        }
    }

    return 0;
}
