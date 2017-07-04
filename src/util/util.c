
#include <stdlib.h>
#include "util.h"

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
    return quot;
}

int INT_REM(int a, int b){
    int rem = div(a, b).rem;
    return rem;
}
