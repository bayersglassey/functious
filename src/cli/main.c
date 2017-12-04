
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/vm.h"
#include "fus/compiler.h"
#include "fus/runtime.h"
#include "fus/repl.h"
#include "fus/tests.h"

#define FUS_VERSION_MAJOR "0"
#define FUS_VERSION_MINOR "0"
#define FUS_VERSION_PATCH "0"
#define FUS_VERSION (FUS_VERSION_MAJOR "." FUS_VERSION_MINOR "." FUS_VERSION_PATCH)

void print_help(){
    printf(
        "Functious v%s\n"
        "What to do:\n"
        "  -h  --help   Show this help\n"
        "  -R           Start REPL\n"
        "  -T           Run tests\n"
        "Arguments (after choosing what to do):\n"
        "  -f           Load file\n"
        "  -c           Execute code directly\n"
        "  -d           Debug mode on\n"
        "  -dc          Debug mode on (compiler only)\n"
        "  -dr          Debug mode on (runtime only)\n"
        , FUS_VERSION
    );
}

char *load_file(const char *filename){
    FILE *f = fopen(filename, "r");
    long f_size;
    char *f_buffer;
    size_t n_read_bytes;
    if(f == NULL){
        fprintf(stderr, "Could not open file: %s\n", filename);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    f_buffer = malloc(f_size + 1);
    if(f_buffer == NULL){
        fprintf(stderr, "Could not allocate buffer for file: %s (%li bytes)\n", filename, f_size);
        fclose(f);
        return NULL;
    }
    n_read_bytes = fread(f_buffer, 1, f_size, f);
    fclose(f);
    return f_buffer;
}

int parse_vm_options(struct fus_vm_t *vm, int n_args, char *args[], int arg_i){
    for(int i = arg_i; i < n_args; i++){
        if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *buffer = load_file(filename);
            if(buffer == NULL)return 1;
            RET_IF_NZ(fus_vm_exec(vm, buffer));
            free(buffer);
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *code = args[i];
            RET_IF_NZ(fus_vm_exec(vm, code));
        }else if(strcmp(args[i], "-d") == 0){
            printf("Debug mode on\n");
            vm->compiler->debug_print_step = true;
            vm->runtime->debug_print_step = true;
        }else if(strcmp(args[i], "-dc") == 0){
            printf("Debug mode on (compiler only)\n");
            vm->compiler->debug_print_step = true;
        }else if(strcmp(args[i], "-dr") == 0){
            printf("Debug mode on (runtime only)\n");
            vm->runtime->debug_print_step = true;
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }
    return 0;
}

int repl(int n_args, char *args[], int arg_i){
    printf("Functious REPL:\n");

    struct fus_vm_t *vm = fus_vm_create();
    if(vm == NULL)return 1;

    RET_IF_NZ(parse_vm_options(vm, n_args, args, arg_i));
    RET_IF_NZ(fus_repl(vm));

    printf("REPL OK\n");
    return 0;
}

int run_tests(int n_args, char *args[], int arg_i){
    printf("Functious Tests:\n");

    struct fus_vm_t *vm = fus_vm_create();
    if(vm == NULL)return 1;

    RET_IF_NZ(parse_vm_options(vm, n_args, args, arg_i));
    RET_IF_NZ(fus_run_tests(vm));

    return 0;
}

int main(int n_args, char *args[]){

    #define DO_HELP   0
    #define DO_REPL   1
    #define DO_TESTS  2

    int do_what = DO_REPL;

    int i;
    for(i = 1; i < n_args; i++){
        if(strcmp(args[i], "-h") == 0 || strcmp(args[i], "--help") == 0){
            do_what = DO_HELP; i++; break;
        }else if(strcmp(args[i], "-R") == 0){
            do_what = DO_REPL; i++; break;
        }else if(strcmp(args[i], "-T") == 0){
            do_what = DO_TESTS; i++; break;
        }else{
            break;
        }
    }

    int e = 0;
    switch(do_what){
        case DO_REPL:
            e = repl(n_args, args, i); break;
        case DO_TESTS:
            e = run_tests(n_args, args, i); break;
        case DO_HELP:
        default:
            print_help(); break;
    }

    if(e != 0){
        fprintf(stderr, "Exiting with code %i\n", e);
    }

    return e;
}
