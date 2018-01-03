#ifndef _FUS_TYPE_H_
#define _FUS_TYPE_H_

enum fus_type_e {
    FUS_TYPE_BUILTIN, FUS_TYPE_ACTION, FUS_TYPE_TYPE,
    FUS_TYPE_BOOL, FUS_TYPE_INT, FUS_TYPE_SYM,
    FUS_TYPE_ARR, FUS_TYPE_STR,
    FUS_TYPES,
};

/* maps chars to FUS_TYPE_ ints */
#define FUS_TYPE_SIGNATURE "nxtbiyas"

extern const char *fus_type_names[FUS_TYPES];
#define FUS_TYPE_NAMES {"builtin", "action", "type", "bool", "int", "sym", "arr", "str"}


enum fus_type_e fus_type_from_c(char c);
int fus_type_to_c(enum fus_type_e type);

int fus_type_find(const char *s, int s_len);
const char *fus_type_get_name(enum fus_type_e t);

#endif