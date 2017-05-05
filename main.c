
#include <stdio.h>
#include <string.h>
#include <stdbool.h>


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

    return 0;
}

