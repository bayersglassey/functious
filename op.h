#ifndef _FUNCTIOUS_OP_H_
#define _FUNCTIOUS_OP_H_


struct functious_op_t{
    int type;
    const char *name;
    const char *sym;
};


struct functious_op_tree_t{
    char c;
    struct functious_op_t *op;
    struct functious_op_regex_t *hit;
    struct functious_op_regex_t *miss;
};

struct functious_op_tree_t *functious_op_tree(char c);
struct functious_op_tree_t *functious_op_tree_add(const char *s, struct functious_op_t *op);
struct functious_op_t *functious_op_tree_find(struct functious_op_tree_t *tree, const char *s);


#endif