
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdbool.h>


bool startswith(const char *str1, const char *str2){
    return strncmp(str1, str2, strlen(str1)) == 0;
}

int isgraph2(int c){
    /* Obviously ' ' is graphical... siigh */
    if(c == ' ')return true;
    return isgraph(c);
}

char graph2(char c){
    if(isgraph2(c))return c;
    else return '?';
}

void print_escaped(char *s){
    putchar('"');
    while(s != NULL && *s != '\0'){
        char c = *s;
        if(isgraph2(c)){
            putchar(c);
        }else{
            printf("[%i]", c);
        }
    s++;
    }
    putchar('"');
}
