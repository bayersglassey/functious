
#include <stdlib.h>
#include <stdio.h>
#include "util.h"

int INT_MIN(int a, int b){
    return a <= b? a: b;
}

int INT_MAX(int a, int b){
    return a >= b? a: b;
}


int INT_POW(int base, int exp){
    int result = 1;
    while (exp)
    {
        if (exp & 1)
           result *= base;
        exp /= 2;
        base *= base;
    }
    return result;
}

int INT_QUO(int a, int b){
    int quot = div(a, b).quot;
    if(a<0){
        quot += b<0? 1: -1;
    }
    return quot;
}

int INT_REM(int a, int b){
    int rem = div(a, b).rem;
    if(a<0){
        rem += b<0? -b: b;
    }
    return rem;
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

