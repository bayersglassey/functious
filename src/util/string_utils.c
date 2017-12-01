
#include <stdio.h>
#include <stdlib.h>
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

const char *string_or_null(const char *s){
    return s == NULL? "<NULL>": s;
}
const char *nonull_string(const char *s){
    return s == NULL? "": s;
}

size_t strnlen(const char *s, size_t maxlen){
    size_t len = 0;
    while(len < maxlen && s[len] != '\0')len++;
    return len;
}

char *strdup(const char *s1){
    char *s2 = malloc(strlen(s1) + 1);
    if(s2 == NULL)return NULL;
    strcpy(s2, s1);
    return s2;
}

char *strndup(const char *s1, size_t len){
    size_t s_len = strnlen(s1, len);
    char *s2 = malloc(s_len + 1);
    if(s2 == NULL)return NULL;
    strncpy(s2, s1, len);
    s2[s_len] = '\0';
    return s2;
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
