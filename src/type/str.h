#ifndef _FUNCTIOUS_TYPE_STR_H_
#define _FUNCTIOUS_TYPE_STR_H_

struct functious_str_t {
    // For now just stores a C string.
    // Later we do fancy things wish hashes, I'm sure.
    char *s;
};

struct functious_str_t functious_str();
struct functious_str_t functious_str_parse(const char *s);
void functious_str_print(struct functious_str_t fs);

#endif