
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "string_utils.h"
#include "lexer.h"
#include "parser.h"


void parser_test(){
    int e;

    printf(
        "Parser test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin);
    struct functious_parser_t parser;

    e = functious_parser_init(&parser);
    if(e < 0){
        printf("Parser test: Error %i: Couldn't initialize parser!\n", e);
        return;
    }

    do{
        printf("> ");

        e = functious_parser_parse_line(&parser, &lexer);
        if(e < 0){
            printf("Parser test: Error %i: Couldn't parse line!\n", e);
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
        "Done parser test!\n"
    );
}

void lexer_test(){
    printf(
        "Lexer test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin);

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
        "Done lexer test!\n"
    );
}

void print_help(){
    const char *HELP =
        "Functious v0.0.0\n"
        "Options:\n"
        "\n"
        " -? -h   Displays this help message\n"
        "\n"
    ;
    printf(HELP);
}

int main(int argc, char *argv[]){
    if(argc <= 1){
        print_help();
        return 0;
    }else{
        int i;
        int ignore_options = false;
        for(i=0; i<argc; i++){
            char *arg = argv[i];
            int arg_len = strlen(arg);
            if(arg_len >= 1 && !ignore_options && arg[0] == '-'){
                if(arg_len == 1){
                    ignore_options = true;
                }else{
                    int arg_i;
                    for(arg_i=1; arg_i<arg_len; arg_i++){
                        char c = arg[arg_i];
                        switch(c){
                            case '?':
                            case 'h': {
                                print_help();
                                return 0;
                            }
                            case 'L': {
                                lexer_test();
                                return 0;
                            }
                            case 'P': {
                                parser_test();
                                return 0;
                            }
                            default: {
                                printf("Unrecognized option '%c' in \"%s\"\n", c, arg);
                                return 1;
                            }
                        }
                    }
                }
            }
        }
    }

    print_help();
    return 0;
}

