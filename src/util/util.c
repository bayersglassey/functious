
#include <stdlib.h>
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
