#ifndef _FUS_NAMETABLE_H_
#define _FUS_NAMETABLE_H_


#define MIN_SYM_NAMES_SIZE 4


struct fus_name_t {
    int sym_i;
    const char *name;
};

struct fus_nametable_node_t {
    char c;
    struct fus_name_t name;
    struct fus_nametable_node_t *hit;
    struct fus_nametable_node_t *miss;
};

struct fus_nametable_t {
    struct fus_nametable_node_t *nodes;
    int n_syms;
    size_t sym_names_size;
    const char **sym_names;
};


struct fus_nametable_t *fus_nametable_create();
void fus_nametable_destroy(struct fus_nametable_t *nametable);
int fus_nametable_add(struct fus_nametable_t *table, const char *name, int name_len, struct fus_nametable_node_t *node);
struct fus_nametable_node_t *fus_nametable_get(struct fus_nametable_t *table, const char *name, int name_len);


#endif