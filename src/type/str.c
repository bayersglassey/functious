
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../util/string_utils.h"
#include "str.h"

struct functious_str_t functious_str(){
    struct functious_str_t fs;
    fs.s = NULL;
    return fs;
}

struct functious_str_t functious_str_parse(const char *s){
    struct functious_str_t fs = functious_str();
    int s_len = strlen(s);
    fs.s = malloc(sizeof(*fs.s) * s_len);
    if(fs.s != NULL){
        strcpy(fs.s, s);
    }
    return fs;
}

void functious_str_print(struct functious_str_t fs){
    printf("Str");
    if(fs.s == NULL){
        printf(" s=NULL");
        return;
    }
    printf(" s=");
    print_escaped(fs.s);
}

