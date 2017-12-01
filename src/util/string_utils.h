#ifndef _FUNCTIOUS_STRING_UTILS_H_
#define _FUNCTIOUS_STRING_UTILS_H_

#include <stdlib.h>
#include <stdbool.h>

bool startswith(const char *str1, const char *str2);
char makeprint(char c);
const char *string_or_null(const char *s);
const char *nonull_string(const char *s);
size_t strnlen(const char *s, size_t maxlen);
char *strdup(const char *s1);
char *strndup(const char *s1, size_t len);
void print_escaped(char *s);

#endif