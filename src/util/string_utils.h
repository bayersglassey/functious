#ifndef _FUNCTIOUS_STRING_UTILS_H_
#define _FUNCTIOUS_STRING_UTILS_H_

#include <stdbool.h>

bool startswith(const char *str1, const char *str2);
char makeprint(char c);
const char *string_or_NULL(const char *s);
char *strdup(const char *s1);
void print_escaped(char *s);

#endif