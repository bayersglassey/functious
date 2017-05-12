
#include "utils/tester.h"
#include "lexer.h"
#include "test_lexer.h"

int functious_test_lexer(){

    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, NULL, "123\"ASD\"xxx");

    static const int token_types_len = 5;
    int token_types[] = {
        FUNCTIOUS_TOKEN_TYPE_INTEGER,
        FUNCTIOUS_TOKEN_TYPE_STRING,
        FUNCTIOUS_TOKEN_TYPE_NAME,
        FUNCTIOUS_TOKEN_TYPE_EOF,
        FUNCTIOUS_TOKEN_TYPE_EOF
    };

    int token_type_i;
    for(token_type_i = 0; token_type_i < token_types_len; token_type_i++){
        functious_lexer_get_token(&lexer);
        FUNCTIOUS_ASSERT(lexer.token.type == token_types[token_type_i], "Got wrong token");
    }

    return 0;
}
