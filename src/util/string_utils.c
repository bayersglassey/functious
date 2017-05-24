
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdbool.h>


bool startswith(const char *str1, const char *str2){
    return strncmp(str1, str2, strlen(str1)) == 0;
}

char makeprint(char c){
    if(isprint(c))return c;
    else return '?';
}

const char *string_or_NULL(const char *s){
    return s == NULL ? "<NULL>" : s;
}

void print_escaped(char *s){
    putchar('"');
    while(s != NULL && *s != '\0'){
        char c = *s;
        if(isprint(c)){
            putchar(c);
        }else{
            printf("[%i]", c);
        }
        s++;
    }
    putchar('"');
}
