
#include <assert.h>
#include <stdio.h>

#include "int.h"

struct functious_int_t functious_int(){
    struct functious_int_t fi;
    fi.i = 0;
    return fi;
}

struct functious_int_t functious_int_parse(const char *s){
    struct functious_int_t fi = functious_int();
    while(*s != '\0'){
        int i = *s - '0';
        assert(i >= 0 && i <= 9);
        fi.i = fi.i * 10 + i;
    }
    return fi;
}

void functious_int_print(struct functious_int_t fi){
    printf("Int");
    printf(" i=%i", fi.i);
}
