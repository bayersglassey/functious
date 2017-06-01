
#include <stdio.h>
#include <stdlib.h>
#include "bytecode.h"

#define TRY_MALLOC(T, x) T *x = malloc(sizeof(*x))


struct nametable_t *nametable(){
    struct nametable_t *nametable = malloc(sizeof(*nametable));
    if(nametable == NULL)return NULL;
    return nametable;
}

struct functious_compiler_t *functious_compiler(){
    struct functious_compiler_t *compiler = malloc(sizeof(*compiler));
    if(compiler == NULL)return NULL;
    compiler->code = NULL;
    compiler->nametable = nametable();
    compiler->action_blocks = NULL;
    compiler->lambda_templates = NULL;
    return compiler;
}

int functious_compiler_compile(struct functious_compiler_t *compiler, const char *code){
    compiler->code = code;
    return 0;
}


