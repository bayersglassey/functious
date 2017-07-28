
#include "includes.h"
#include "version.h"
#include "util/string_utils.h"
#include "util/util.h"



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
        " -t                       Runs various tests\n"
        " -v                       Increase verbosity by 1\n"
        " -d                       Turn on debugging\n"
        " -r                       Toggle whether to run compiled code\n"
        " -p                       Cycle prettyprint output:\n"
        "                            0: not pretty\n"
        "                            1: pretty\n"
        "                            2: even lambdas are pretty\n"
    );
}

int nametable_test(){
    #define TABLE_GET(table, s) { \
        struct nametable_node_t *node = nametable_get((table), (s), strlen(s)); \
        printf("TABLE_GET(%s) = %i\n", \
            (s), \
            node->name.sym_i \
        ); \
    }
    struct nametable_t *table = make_nametable();

    printf("NAMETABLE TEST:\n\n");

    TABLE_GET(table, "cat");
    TABLE_GET(table, "bat");
    TABLE_GET(table, "bark");
    TABLE_GET(table, "car");
    TABLE_GET(table, "cards");
    TABLE_GET(table, "c");
    TABLE_GET(table, "ZZZ");
    TABLE_GET(table, "z");
    TABLE_GET(table, "zz");
    TABLE_GET(table, "zzz  \\o/");

    TABLE_GET(table, "bark");
    TABLE_GET(table, "ZZZ");
    TABLE_GET(table, "c");
    TABLE_GET(table, "cards");

    TABLE_GET(table, "00");
    TABLE_GET(table, "01");
    TABLE_GET(table, "02");
    TABLE_GET(table, "03");
    TABLE_GET(table, "04");
    TABLE_GET(table, "05");
    TABLE_GET(table, "06");
    TABLE_GET(table, "07");
    TABLE_GET(table, "08");
    TABLE_GET(table, "09");
    TABLE_GET(table, "10");
    TABLE_GET(table, "11");
    TABLE_GET(table, "12");
    TABLE_GET(table, "13");
    TABLE_GET(table, "14");
    TABLE_GET(table, "15");
    TABLE_GET(table, "16");
    TABLE_GET(table, "17");
    TABLE_GET(table, "18");
    TABLE_GET(table, "18");
    TABLE_GET(table, "18");

    printf("NAMETABLE:\n");
    prettyprint_nametable(table);
    printf("\n");

    printf("NAMETABLE NAME LIST:\n");
    for(int i = 0; i < table->sym_names_size; i++){
        printf("  %s\n", string_or_NULL(table->sym_names[i]));
    }
    printf("\n");

    return 0;
}

int object_test(){
    #define NODE_SET(node, name_entry, value) { \
        printf("NODE_SET(%s, %s, %i, %s)\n", #node, (name_entry)->name, (name_entry)->sym_i, #value); \
        (node) = obj_node_set((node), (name_entry), (value)); \
        prettyprint_obj_node((node), 1); \
        printf("\n"); \
    }
    struct nametable_t *table = make_nametable();
    struct obj_node_t *node1 = NULL;
    struct obj_node_t *node2 = NULL;

    struct name_entry_t *A = &nametable_get(table, "A", 1)->name;
    struct name_entry_t *B = &nametable_get(table, "B", 1)->name;
    struct name_entry_t *C = &nametable_get(table, "C", 1)->name;
    struct name_entry_t *D = &nametable_get(table, "D", 1)->name;
    struct name_entry_t *E = &nametable_get(table, "E", 1)->name;

    printf("NODE TEST:\n\n");

    NODE_SET(node1, A, make_value_int(0));
    NODE_SET(node1, C, make_value_int(3));
    NODE_SET(node1, B, make_value_int(2));
    NODE_SET(node1, E, make_value_int(6));
    NODE_SET(node1, A, make_value_int(0));

    node2 = node1;
    NODE_SET(node2, D, make_value_int(5));
    NODE_SET(node2, C, make_value_int(3));

    return 0;
    #undef NODE_SET
}

int test_picker(){
    char pick_test;
    printf("Which test? 1=nametable 2=object >");
    pick_test = getchar();

    if(pick_test == '1')return nametable_test();
    else if(pick_test == '2')return object_test();

    printf("Invalid option '%c'... gotta be '1' or '2'\n", pick_test);
    return -1;
}

int compile_file(struct functious_compiler_t *compiler, const char *fname){
    int e;
    FILE *f = fopen(fname, "r");
    long f_size;
    char *f_buffer;
    size_t n_read_bytes;
    if(f == NULL){
        printf("Could not open file: %s\n", fname);
        return -1;
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    f_buffer = malloc(f_size + 1);
    if(f_buffer == NULL){
        printf("Could not allocate buffer for file: %s (%li bytes)\n", fname, f_size);
        fclose(f);
        return -1;
    }
    n_read_bytes = fread(f_buffer, 1, f_size, f);
    fclose(f);

    f_buffer[n_read_bytes] = '\0';
    if(compiler->verbosity > 0)printf("Got file contents:\n%s\n", f_buffer);

    e = functious_compiler_compile(compiler, f_buffer, fname);
    if(e){
        printf("Could not compile file: %s\n", fname);
        return e;
    }
    if(compiler->verbosity > 0)printf("Compiled file: %s\n", fname);
    return 0;
}

int compile_stream(struct functious_compiler_t *compiler, FILE *stream){
    int e;
    const long F_CHUNK_SIZE = 16;
    long f_size = 0;
    char *f_buffer = NULL;
    char *f_bufptr;
    int newlines;
    const int MAX_NEWLINES = 2;

    do{
        // quick and dirty way to slurp stdin until we get a proper REPL

        f_size += F_CHUNK_SIZE;
        f_buffer = realloc(f_buffer, f_size);
        if(f_buffer == NULL){
            printf("Could not reallocate stream buffer (%li bytes)\n", f_size);
            return -1;
        }

        f_bufptr = f_buffer + f_size - F_CHUNK_SIZE;

        newlines = 0;
        do{
            char c = fgetc(stream);
            *f_bufptr = c;
            f_bufptr++;
            if(c == '\n')newlines++;
            else newlines = 0;
        }while(newlines < MAX_NEWLINES && f_bufptr < f_buffer + f_size);
    }while(newlines < MAX_NEWLINES);
    if(compiler->verbosity > 0)printf("Got stream contents:\n%s\n", f_buffer);

    e = functious_compiler_compile(compiler, f_buffer, "[stream]");
    if(e){
        printf("Could not compile from stream\n");
        return e;
    }
    if(compiler->verbosity > 0)printf("Compiled from stream\n");
    return 0;
}

int main(int argc, char *argv[]){
    int e;
    int n_source_strings = 0;
    int n_source_streams = 0;
    int n_source_files = 0;
    int n_imports = 0;
    int arg_i = 1;
    int run = 1;
    int prettyprint = 0;
    struct functious_compiler_t *compiler = make_functious_compiler();
    if(argc == 1){
        print_help();
        return 0;
    }
    while(arg_i < argc){
        const char *arg = argv[arg_i];
        int arg_len = strlen(arg);
        if(arg_len >= 1 && arg[0] == '-'){
            if(arg_len == 1){
                n_source_streams++;
                RET_IF_LTZ(compile_stream(compiler, stdin));
            }else{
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
                                e = functious_compiler_compile(compiler, arg, "[source string]");
                                if(e){
                                    printf("Could not compile source string #%i\n", n_source_strings);
                                    exit(e);
                                }
                                if(compiler->verbosity > 0)printf("Compiled source string #%i\n", n_source_strings);
                                break;
                            case 'f':
                                arg_i++;
                                n_source_files++;
                                if(arg_c[1] != '\0' || arg_i >= argc){
                                    printf("Expected argument after option '%c' in \"%s\"\n", c, arg);
                                    return -1;
                                }
                                arg = argv[arg_i];
                                RET_IF_LTZ(compile_file(compiler, arg));
                                break;
                            case 'h':
                                print_help();
                                return 0;
                            case 't':
                                return test_picker();
                            case 'v':
                                compiler->verbosity++;
                                break;
                            case 'd':
                                compiler->debug ^= 1;
                                break;
                            case 'p':
                                prettyprint = (prettyprint + 1) % 3;
                                break;
                            case 'r':
                                run ^= 1;
                                break;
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
        RET_IF_LTZ(compile_file(compiler, arg));
        arg_i++;
    }

    struct action_slice_t *main_action_slices = compiler->code_stack == NULL? NULL: compiler->code_stack->action_slices;
    struct env_node_t *main_var_env = compiler->var_env;

    {
        // Go through the list of import stack nodes -- which at this point should
        // have filenames but no action_slices -- and compile them.
        struct import_stack_node_t *node = compiler->import_stack;
        while(node != NULL){
            printf("Importing file: %s\n", node->filename);
            n_source_files++;
            RET_IF_LTZ(functious_compiler_new_global_env(compiler));
            RET_IF_LTZ(compile_file(compiler, node->filename));
            node->action_slices = compiler->code_stack == NULL? NULL: compiler->code_stack->action_slices;
            node->var_env = compiler->var_env;
            node = node->next;
        }
    }

    if(compiler->verbosity > 0){
        printf("Compiled successfully! (%i files, %i strings, %i streams, %i imports)\n",
            n_source_files, n_source_strings, n_source_streams, n_imports
        );
    }

    if(run){
        int depth = prettyprint==2? 1: prettyprint==1? 0: -1;
        struct runtime_t *runtime = make_runtime(compiler->nametable, main_action_slices, main_var_env);
        RET_IF_LTZ(runtime_run(runtime));
        repr_runtime_stack(depth, runtime->stack);
        printf("\n");
    }

    return 0;
}

