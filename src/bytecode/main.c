
#include "includes.h"
#include "../version.h"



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
        " -f FILE                  Compiles FILE as a source file\n"
        " -c CODE                  Compiles CODE as a source string\n"
    );
}

void compile_file(struct functious_compiler_t *compiler, const char *fname){
    int e;
    FILE *f = fopen(fname, "r");
    long f_size;
    char *f_buffer;
    size_t n_read_bytes;
    if(f == NULL){
        printf("Could not open file: %s\n", fname);
        exit(1);
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    f_buffer = malloc(f_size + 1);
    if(f_buffer == NULL){
        printf("Could not allocate buffer for file: %s (%li bytes)\n", fname, f_size);
        fclose(f);
        exit(1);
    }
    n_read_bytes = fread(f_buffer, 1, f_size, f);
    fclose(f);

    f_buffer[n_read_bytes] = '\0';
    printf("Got file contents:\n%s\n", f_buffer);

    e = functious_compiler_compile(compiler, f_buffer);
    if(e){
        printf("Could not compile file: %s\n", fname);
        exit(e);
    }
    printf("Compiled file: %s\n", fname);
}

int main(int argc, char *argv[]){
    int e;
    int n_source_strings = 0;
    int n_source_files = 0;
    int arg_i = 1;
    struct functious_compiler_t *compiler = make_functious_compiler();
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
                                n_source_strings++;
                                if(arg_c[1] != '\0' || arg_i >= argc){
                                    printf("Expected argument after option '%c' in \"%s\"\n", c, arg);
                                    return -1;
                                }
                                arg = argv[arg_i];
                                e = functious_compiler_compile(compiler, arg);
                                if(e){
                                    printf("Could not compile source string #%i\n", n_source_strings);
                                    exit(e);
                                }
                                printf("Compiled source string #%i\n", n_source_strings);
                                break;
                            case 'f':
                                arg_i++;
                                n_source_files++;
                                if(arg_c[1] != '\0' || arg_i >= argc){
                                    printf("Expected argument after option '%c' in \"%s\"\n", c, arg);
                                    return -1;
                                }
                                arg = argv[arg_i];
                                compile_file(compiler, arg);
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
        n_source_files++;
        compile_file(compiler, arg);
        arg_i++;
    }
    printf("Compiled successfully! (%i files, %i strings)\n", n_source_files, n_source_strings);
    print_functious_compiler(compiler, "\n");
    printf("\n");
    return 0;
}

