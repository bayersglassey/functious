#ifndef _FUNCTIOUS_TYPE_INT_H_
#define _FUNCTIOUS_TYPE_INT_H_

struct functious_int_t {
    // For now just stores a C int.
    // Later we can do bigints.
    int i;
};

struct functious_int_t functious_int();
struct functious_int_t functious_int_parse(const char *s);
void functious_int_print(struct functious_int_t fi);

#endif