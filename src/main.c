
#include <stdio.h>
#include <string.h>
#include <getopt.h>
#include <ctype.h>

#include "utils/logger.h"
#include "lexer.h"
#include "parser.h"


int test_lexer(){
    int e;
    int failures = 0;

    printf("Testing lexer...\n");

    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, NULL, "123\"ASD\"xxx");

    functious_lexer_get_token(&lexer);
    if(lexer.token.type != FUNCTIOUS_TOKEN_TYPE_INTEGER)failures++;

    functious_lexer_get_token(&lexer);
    if(lexer.token.type != FUNCTIOUS_TOKEN_TYPE_STRING)failures++;

    functious_lexer_get_token(&lexer);
    if(lexer.token.type != FUNCTIOUS_TOKEN_TYPE_NAME)failures++;

    functious_lexer_get_token(&lexer);
    if(lexer.token.type != FUNCTIOUS_TOKEN_TYPE_EOF)failures++;

    functious_lexer_get_token(&lexer);
    if(lexer.token.type != FUNCTIOUS_TOKEN_TYPE_EOF)failures++;

    if(failures > 0){
        printf("*** LEXER TEST FAILED: %i TESTS FAILED\n", failures);
        return -1;
    }else{
        printf("*** LEXER TEST PASSED!\n");
        return 0;
    }
}

int test_suite(){
    int e;
    int failures = 0;

    printf("Running test suite...\n");

    e = test_lexer();
    if(e < 0)failures++;

    if(failures > 0){
        printf("*** SUITE FAILED: %i CASES FAILED\n", failures);
        return -1;
    }else{
        printf("*** SUITE PASSED!\n");
        return 0;
    }
}

void cli_parser(const char *strbuf){
    int e;

    printf(
        "Parser interactive test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin, strbuf);
    struct functious_parser_t parser;

    e = functious_parser_init(&parser);
    if(e < 0){
        printf("Parser interactive test: Error %i: Couldn't initialize parser!\n", e);
        return;
    }

    do{
        printf("> ");

        e = functious_parser_parse_line(&parser, &lexer);
        if(e < 0){
            printf("Parser interactive test: Error %i: Couldn't parse line!\n", e);
            return;
        }

        printf("=> ");
        //functious_parser_print(&parser);
        functious_term_print(functious_parser_get_term(&parser));
        printf("\n");
    }while(
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_ERROR &&
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_EOF
    );

    printf("Last token was:\n");
    functious_token_print(&lexer.token);
    printf("\n");

    printf(
        "----------------\n"
        "Done parser interactive test!\n"
    );
}

void cli_lexer(const char *strbuf){
    printf(
        "Lexer interactive test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin, strbuf);

    do{
        functious_lexer_get_token(&lexer);
        functious_token_print(&lexer.token);
        printf("\n");
    }while(
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_ERROR &&
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_EOF
    );

    printf("Last token was:\n");
    functious_token_print(&lexer.token);
    printf("\n");

    printf(
        "----------------\n"
        "Done lexer interactive test!\n"
    );
}

void print_help(){
    const char *HELP =
        "Functious v0.0.0\n"
        "\n"
        "Options:\n"
        "\n"
        " -h      Displays this help message\n"
        "\n"
        " -L      Lexer interactive test\n"
        " -P      Parser interactive test\n"
        " -T      Automatic test suite\n"
        "\n"
        "Options taking input:\n"
        " -c <code>     Lexer gets input from passed string instead of stdin\n"
        "\n"
    ;
    printf(HELP);
}



int main(int argc, char *argv[]){
    int argi;
    int c;
    char action = '\0';
    char *code_from_cli = NULL;
    while((c = getopt(argc, argv, "c:TLPh")) != -1){
        switch(c){
            case 'c':
                code_from_cli = optarg;
                printf("GOT CODE FROM CLI: %s\n", code_from_cli);
                break;
            case 'T':
            case 'L':
            case 'P':
            case 'h':
                action = c;
                break;
            case '?':
                break;
            default:
                printf("Error: Unrecognized getopt return value: %i\n", c);
                return -1;
        }
    }

    for(argi = optind; argi < argc; argi++){
        printf("Non-option argument \"%s\"\n", argv[argi]);
    }

    functious_logger = stdout;

    switch(action){
        case 'T':
            test_suite();
            break;
        case 'L':
            cli_lexer(code_from_cli);
            break;
        case 'P':
            cli_parser(code_from_cli);
            break;
        case 'h':
        default:
            print_help();
            break;
    }

    return 0;
}

