
#include "includes.h"
#include "version.h"
#include "util/string_utils.h"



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
        " -r                       Run compiled code\n"
    );
}

int nametable_test(){
    #define TABLE_GET(table, name) { \
        struct nametable_node_t *node = nametable_get((table), (name), strlen(name)); \
        printf("TABLE_GET(%s) = %i\n", \
            (name), \
            node->sym.sym_i \
        ); \
        printf("\n"); \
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
    #define NODE_SET(node, sym_i, value) { \
        printf("NODE_SET(%s, %i, %s)\n", #node, (sym_i), #value); \
        (node) = object_node_set((node), (sym_i), (value)); \
        prettyprint_object_node((node), 1); \
        printf("\n"); \
    }
    struct object_node_t *node1 = NULL;
    struct object_node_t *node2 = NULL;

    printf("NODE TEST:\n\n");

    NODE_SET(node1, 0, make_value_int(0));
    NODE_SET(node1, 3, make_value_int(3));
    NODE_SET(node1, 2, make_value_int(2));
    NODE_SET(node1, 6, make_value_int(6));
    NODE_SET(node1, 0, make_value_int(0));

    node2 = node1;
    NODE_SET(node2, 5, make_value_int(5));
    NODE_SET(node2, 3, make_value_int(3));

    return 0;
    #undef NODE_SET
}

int stack_test(){
    #define NODE_SET(node, val) { \
        printf("NODE_SET(%s, %s)\n", #node, #val); \
        (node) = make_stack_node((val), (node)); \
        struct stack_node_t *temp_node = (node); \
        while(temp_node != NULL){ \
            printf("  "); \
            print_value(temp_node->value); \
            printf("\n"); \
            temp_node = temp_node->next; \
        } \
        printf("\n"); \
    }
    struct stack_node_t *node = NULL;

    printf("STACK TEST:\n\n");

    NODE_SET(node, make_value_int(1));
    NODE_SET(node, make_value_int(2));
    NODE_SET(node, make_value_int(3));

    return 0;
    #undef NODE_SET
}

int test_picker(){
    char pick_test;
    printf("Which test? 1=nametable 2=object 3=stack >");
    pick_test = getchar();

    if(pick_test == '1')return nametable_test();
    else if(pick_test == '2')return object_test();
    else if(pick_test == '3')return stack_test();

    printf("Invalid option '%c'... gotta be '1' '2' or '3'\n", pick_test);
    return -1;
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
    int run = 0;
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
                            case 't':
                                return test_picker();
                            case 'v':
                                compiler->verbosity++;
                                break;
                            case 'd':
                                compiler->debug = 1;
                                break;
                            case 'r':
                                run = 1;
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
        compile_file(compiler, arg);
        arg_i++;
    }
    printf("Compiled successfully! (%i files, %i strings)\n", n_source_files, n_source_strings);

    if(run){
        int e;
        struct runtime_t *runtime = make_runtime(compiler->nametable, compiler->code_stack->action_slices);
        while(runtime->action_slice != NULL){
            e = runtime_step(runtime);
            if(e < 0)return e;
        }
        printf("Successfully ran compiled code!\n");
        prettyprint_runtime_stack(runtime->stack);
    }

    return 0;
}

