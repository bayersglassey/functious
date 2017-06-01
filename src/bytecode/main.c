
#include <stdio.h>
#include <string.h>
#include "../version.h"
#include "bytecode.h"



void print_version(){
    printf("Functious %s\n", FUNCTIOUS_VERSION);
}

void print_help(){
    print_version();
    printf(
        "Usage: functious [OPTION] [FILE ...]\n"
        "Compiles FILE as a source file\n"
        " -h, --help               Displays this help text and exits\n"
        "     --version            Displays version and exits\n"
        " -c CODE                  Compiles CODE as a source string\n"
    );
}

int main(int argc, char *argv[]){
    int arg_i = 1;
    struct functious_compiler_t *compiler = functious_compiler();
    if(argc == 1){
        print_help();
        return 0;
    }
    while(arg_i < argc){
        const char *arg = argv[arg_i];
        int arg_len = strlen(arg);
        if(arg_len >= 1 && arg[0] == '-'){
            if(arg_len >= 2){
                if(arg[1] == '-'){
                    const char *arg_name = arg+2;
                    if(*arg_name == '\0'){
                        arg_i++;
                        break;
                    }else if(strcmp(arg_name, "help") == 0){
                        print_help();
                        return 0;
                    }else if(strcmp(arg_name, "version") == 0){
                        print_version();
                        return 0;
                    }else{
                        printf("Unrecognized option \"%s\"\n", arg);
                        return -1;
                    }
                }else{
                    const char *arg_c = arg+1;
                    while(*arg_c != '\0'){
                        char c = *arg_c;
                        switch(c){
                            case 'a':
                                printf("AAAA!!!!\n");
                                break;
                            case 'c':
                                arg_i++;
                                if(arg_c[1] != '\0' || arg_i >= argc){
                                    printf("Expected argument after option '%c' in \"%s\"\n", c, arg);
                                    return -1;
                                }
                                arg = argv[arg_i];
                                functious_compiler_compile(compiler, arg);
                                break;
                            case 'h':
                                print_help();
                                return 0;
                            default:
                                printf("Unrecognized option '%c' in \"%s\"\n", c, arg);
                                return -1;
                        }
                        arg_c++;
                    }
                }
            }
        }else{
            break;
        }
        arg_i++;
    }
    while(arg_i < argc){
        const char *arg = argv[arg_i];
        printf("File: %s\n", arg);
        arg_i++;
    }
    return 0;
}

