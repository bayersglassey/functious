
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "lexer.h"
#include "parser.h"


bool startswith(const char *str1, const char *str2){
    return strncmp(str1, str2, strlen(str1)) == 0;
}

void print_help(){
    const char *HELP =
        "Options:\n"
        "\n"
        " -? -h   Displays this help message\n"
    ;
    printf(HELP);
}

void lexer_test(){
    printf(
        "Lexer test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin);
    while(
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_ERROR &&
        lexer.token.type != FUNCTIOUS_TOKEN_TYPE_EOF
    ){
        functious_token_print(&lexer.token);
        printf("\n");
        functious_lexer_get_token(&lexer);
    }
    printf("Last token was:\n");
    functious_token_print(&lexer.token);
    printf("\n");
    printf(
        "----------------\n"
        "Done lexer test!\n"
    );
}

void parser_test(){
    printf(
        "Parser test!\n"
        "-----------\n"
    );
    struct functious_lexer_t lexer;
    functious_lexer_init(&lexer, stdin);
    struct functious_parser_t parser;
    functious_parser_init(&parser, &lexer);
    printf(
        "----------------\n"
        "Done parser test!\n"
    );
}

int main(int argc, char *argv[]){
    if(argc <= 1){
        // print_help();
        // return 0;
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

    printf(
        "No action taken.\n"
        "Try -L (lexer test) or -P (parser test).\n"
        "Try -h for help."
    );

    return 0;
}

