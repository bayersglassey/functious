#ifndef _FUNCTIOUS_OP_H_
#define _FUNCTIOUS_OP_H_


#define FUNCTIOUS_OP_TYPE_ERROR      -1
#define FUNCTIOUS_OP_TYPE_PAREN       0
#define FUNCTIOUS_OP_TYPE_ENDPAREN    1
#define FUNCTIOUS_OP_TYPE_DOT         2
#define FUNCTIOUS_OP_TYPE_APPLY       3
#define FUNCTIOUS_OP_TYPE_REVAPPLY    4
#define FUNCTIOUS_OP_TYPE_LAMBDA      5
#define FUNCTIOUS_OP_TYPE_OBJ         6
#define FUNCTIOUS_OP_TYPE_LIST        7
#define FUNCTIOUS_OP_TYPE_ASSIGN      8

#define FUNCTIOUS_OP_PREC_ERROR    -1
#define FUNCTIOUS_OP_PREC_NONE      0
#define FUNCTIOUS_OP_PREC_ATOM      1
#define FUNCTIOUS_OP_PREC_PAREN     2
#define FUNCTIOUS_OP_PREC_ENDPAREN  3
#define FUNCTIOUS_OP_PREC_HI        4
#define FUNCTIOUS_OP_PREC_LO        5


struct functious_op_t{
    const char *sym;
    int type;
    int lprec;
    int rprec;
};

struct functious_op_tree_t{
    char c;
    struct functious_op_t *op;
    struct functious_op_tree_t *hit;
    struct functious_op_tree_t *miss;
};



const char *functious_op_type_str(int type);
const char *functious_op_prec_str(int prec);

struct functious_op_t *functious_op(const char *sym, int type, int lprec, int rprec);
void functious_op_print(struct functious_op_t *op);

struct functious_op_tree_t *functious_op_tree(char c);
void functious_op_tree_print(struct functious_op_tree_t *tree);
int functious_op_tree_add(struct functious_op_tree_t **tree, struct functious_op_t *op);
struct functious_op_tree_t *functious_op_tree_scan(struct functious_op_tree_t *tree, char c);
struct functious_op_t *functious_op_tree_find(struct functious_op_tree_t *tree, const char *s);
struct functious_op_tree_t *functious_op_tree_std();

#endif