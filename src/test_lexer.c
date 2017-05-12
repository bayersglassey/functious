
#include "utils/tester.h"
#include "utils/string_utils.h"
#include "token.h"
#include "lexer.h"
#include "test_lexer.h"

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

    static const int token_types_len = 19;
    int token_types[] = {
        FUNCTIOUS_TOKEN_TYPE_NAME, // abc123
        FUNCTIOUS_TOKEN_TYPE_EOL, // \n
        FUNCTIOUS_TOKEN_TYPE_INTEGER, // 123
        FUNCTIOUS_TOKEN_TYPE_NAME, // abc123
        FUNCTIOUS_TOKEN_TYPE_STRING, // "This is a string"
        FUNCTIOUS_TOKEN_TYPE_STRING, // "Strings support these escape characters: \\ \" \n "
        FUNCTIOUS_TOKEN_TYPE_OP, // (
        FUNCTIOUS_TOKEN_TYPE_OP, // )
        FUNCTIOUS_TOKEN_TYPE_OP, // =
        FUNCTIOUS_TOKEN_TYPE_OP, // :
        FUNCTIOUS_TOKEN_TYPE_OP, // .
        FUNCTIOUS_TOKEN_TYPE_OP, // '
        FUNCTIOUS_TOKEN_TYPE_OP, // $
        FUNCTIOUS_TOKEN_TYPE_OP, // @@
        FUNCTIOUS_TOKEN_TYPE_OP, // @
        FUNCTIOUS_TOKEN_TYPE_WHITESPACE,
        FUNCTIOUS_TOKEN_TYPE_EOF,
        FUNCTIOUS_TOKEN_TYPE_EOF,
        FUNCTIOUS_TOKEN_TYPE_EOF
    };

    int token_type_i;
    for(token_type_i = 0; token_type_i < token_types_len; token_type_i++){
        int token_type = token_types[token_type_i];
        functious_lexer_get_token(&lexer);
        FUNCTIOUS_TEST_ASSERT(
            lexer.token.type == token_type,
            "#%i: Got wrong token_type \"%s\", expected \"%s\"",
            token_type_i,
            functious_token_type_str(lexer.token.type),
            functious_token_type_str(token_type)
        );
    }

    return 0;
}
