#ifndef _FUNCTIOUS_BYTECODE_H_
#define _FUNCTIOUS_BYTECODE_H_

#define VALUE_TYPE_NONE   0
#define VALUE_TYPE_INT    1
#define VALUE_TYPE_STR    2
#define VALUE_TYPE_SYM    3
#define VALUE_TYPE_FUN    4
#define VALUE_TYPE_OBJ    5
#define VALUE_TYPE_LST    6
#define VALUE_TYPE_BOOL   7

#define ACTION_NONE          0
#define ACTION_FUNCTIOUS     1
#define ACTION_VERSION       2
#define ACTION_GETVAR        3
#define ACTION_GETPROP       4
#define ACTION_GETPROPDEF    5
#define ACTION_GETMETH       6
#define ACTION_GETMETHDEF    7
#define ACTION_SETVAR        8
#define ACTION_SETPROP       9
#define ACTION_SETPROPDEF   10
#define ACTION_SETMETH      11
#define ACTION_SETMETHDEF   12
#define ACTION_PROP         13
#define ACTION_METH         14
#define ACTION_DUP          15
#define ACTION_DROP         16
#define ACTION_SWAP         17
#define ACTION_PRINT        18
#define ACTION_PRINTSTACK   19
#define ACTION_BREAKPOINT   20
#define ACTION_OBJ          21
#define ACTION_LST          22
#define ACTION_HEAD         23
#define ACTION_TAIL         24
#define ACTION_PUSH         25
#define ACTION_POP          26
#define ACTION_IS_EMPTY     27
#define ACTION_IS_INT       28
#define ACTION_IS_STR       29
#define ACTION_IS_SYM       30
#define ACTION_IS_FUN       31
#define ACTION_IS_OBJ       32
#define ACTION_IS_LST       33
#define ACTION_IS_BOOL      34
#define ACTION_MKLAMBDA     35
#define ACTION_LITERAL      36
#define ACTION_APPLY        37
#define ACTION_NEXT_BLOCK   38

#define FUN_TYPE_NONE          0
#define FUN_TYPE_LAMBDA        1

#define ACTION_BLOCK_ACTIONS_LEN 256

struct int_t {
    int i;
};

struct sym_t {
    int sym_i;
};

struct str_t {
    char *s;
};

struct fun_t {
    int type;
    // if type is FUN_TYPE_LAMBDA, allocate extra space for lambda...
};

struct obj_t {
    int type;
    // if type is OBJ_TYPE_SYMDICT, allocate extra space for object...
};

struct value_t {
    int type;
    int refcount;
    // allocate extra space for actual value...
};

struct lambda_template_t {
    const struct action_block_t *action_block;
    const char *action;
    int upvals_len;
    int *upvals;
    int vars_len;
    struct lambda_template_t *next;
};

struct lambda_t {
    const struct lambda_template_t template;
    struct value_t **upvals;
};

struct object_node_t {
    int sym_i;
    struct object_node *less;
    struct object_node *more;
};

struct object_t {
    struct object_node_t *nodes;
};

struct nametable_node_t {
    char c;
    int sym_i;
    char *sym_name;
    struct nametable_node_t *hit;
    struct nametable_node_t *miss;
};

struct nametable_t {
    struct nametable_node_t *nodes;
    int syms_len;
    const char **sym_names;
};

struct action_block_t {
    char actions[ACTION_BLOCK_ACTIONS_LEN];
    struct action_block_t *next;
};

struct token_t {
    const char *code;
    int code_len;
};

struct functious_compiler_t {
    const char *code;
    struct nametable_t *nametable;
    struct action_block_t *action_blocks;
    struct lambda_template_t *lambda_templates;
};

struct functious_compiler_t *functious_compiler();
int functious_compiler_compile(struct functious_compiler_t *compiler, const char *code);

struct runtime_t {
    const struct nametable_t *nametable;
    const struct lambda_template_t *lambda_templates;
    const struct action_block_t *current_action_block;
    const char *current_action;
};

#endif