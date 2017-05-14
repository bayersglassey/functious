
#include "utils/tester.h"
#include "utils/string_utils.h"
#include "op.h"
#include "term.h"
#include "test_parser.h"



// NOTE: The ASSERT_TERM... macros expect a certain variable to be in scope:
//     struct functious_term_t *assert_term;

#define ASSERT_TERM_BEGIN(term) struct functious_term_t *assert_term=term;

#define ASSERT_TERM(TYPE) \
    FUNCTIOUS_TEST_ASSERT(assert_term != NULL, "Term is NULL"); \
    FUNCTIOUS_TEST_ASSERT( \
        assert_term->type == TYPE, \
        "Term type is %s, expected %s", \
        functious_term_type_str(assert_term->type), \
        functious_term_type_str(TYPE) \
    );

#define ASSERT_TERM_OP(TYPE, OP_TYPE) \
    ASSERT_TERM(TYPE); \
    FUNCTIOUS_TEST_ASSERT(assert_term->op != NULL, "Op is NULL"); \
    FUNCTIOUS_TEST_ASSERT( \
        assert_term->op->type == OP_TYPE, \
        "Op type is %s, expected %s", \
        functious_op_type_str(assert_term->op->type), \
        functious_op_type_str(OP_TYPE) \
    ); \
    struct functious_term_t *old_assert_term = assert_term;

#define ASSERT_SUBTERM_L assert_term = old_assert_term->subterm_l;
#define ASSERT_SUBTERM_R assert_term = old_assert_term->subterm_r;



int functious_test_parser(){

    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, NULL,
        "my_var = 23"
    );

    printf("********ASD");

    struct functious_op_t *op_assign = functious_op_tree_find(lexer.op_tree, "=");

    functious_term_print(
        functious_term_name()
    );

    return 0;

    struct functious_term_t *term = functious_term_binop(
        functious_term_name(),
        functious_term_integer()
    );

    printf("TERM IS: ");
    functious_term_print(term);
    printf("\n");

    return 0;

    ASSERT_TERM_BEGIN(term) {
        ASSERT_TERM_OP(FUNCTIOUS_TERM_TYPE_BINOP, FUNCTIOUS_OP_TYPE_ASSIGN)
        ASSERT_SUBTERM_L {
            ASSERT_TERM(FUNCTIOUS_TERM_TYPE_NAME)
        } ASSERT_SUBTERM_R {
            ASSERT_TERM(FUNCTIOUS_TERM_TYPE_INTEGER)
        }
    }

    return 0;
}

