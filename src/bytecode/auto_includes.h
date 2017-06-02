/* This file was generated automatically by makeheader.c (see http://www.hwaci.com/sw/mkhdr/) */
#include <stdlib.h>
#   define ACTION_BLOCK_ACTIONS_LEN 256
typedef struct action_block_t action_block_t;
struct action_block_t {
        char actions[ACTION_BLOCK_ACTIONS_LEN];
        struct action_block_t *next;
    };
struct action_block_t *make_action_block(struct action_block_t *next);
int action_block_push_action(struct action_block_t *action_block,char action,size_t n_extra_bytes);
#define ACTION_NONE          0
#define ACTION_FUNCTIOUS     1
#define ACTION_VERSION       2
#define ACTION_GETVAR        3 // x
#define ACTION_GETPROP       4 // .x
#define ACTION_GETPROPDEF    5 // :x
#define ACTION_GETMETH       6 // ..x
#define ACTION_GETMETHDEF    7 // ::x
#define ACTION_SETVAR        8 // =x
#define ACTION_SETPROP       9 // =.x
#define ACTION_SETPROPDEF   10 // =:x
#define ACTION_SETMETH      11 // =..x
#define ACTION_SETMETHDEF   12 // =::x
#define ACTION_PROP         13 // .
#define ACTION_METH         14 // ..
#define ACTION_DUP          15
#define ACTION_DROP         16
#define ACTION_SWAP         17
#define ACTION_PRINT        18
#define ACTION_PRINTSTACK   19
#define ACTION_BREAKPOINT   20
#define ACTION_ASSERT       21
#define ACTION_OBJ          22
#define ACTION_LIST         23
#define ACTION_HEAD         24
#define ACTION_TAIL         25
#define ACTION_PUSH         26
#define ACTION_POP          27
#define ACTION_IS_EMPTY     28
#define ACTION_IS_INT       29
#define ACTION_IS_STR       30
#define ACTION_IS_SYM       31
#define ACTION_IS_FUN       32
#define ACTION_IS_OBJ       33
#define ACTION_IS_LIST      34
#define ACTION_IS_BOOL      35
#define ACTION_MKLAMBDA     36
#define ACTION_LITERAL      37
#define ACTION_APPLY        38
#define ACTION_NEXT_BLOCK   39
typedef struct lambda_template_t lambda_template_t;
struct lambda_template_t {
        const struct action_block_t *action_block;
        const char *action;
        int upvals_len;
        int *upvals;
        int vars_len;
        struct lambda_template_t *next;
    };
typedef struct nametable_node_t nametable_node_t;
struct nametable_node_t {
        char c;
        int sym_i;
        char *sym_name;
        struct nametable_node_t *hit;
        struct nametable_node_t *miss;
    };
typedef struct nametable_t nametable_t;
struct nametable_t {
        struct nametable_node_t *nodes;
        int syms_len;
        const char **sym_names;
    };
struct nametable_node_t *make_nametable_node(char c);
struct nametable_t *make_nametable();
typedef struct token_t token_t;
struct token_t {
        const char *code;
        int code_len;
    };
typedef struct functious_compiler_t functious_compiler_t;
struct functious_compiler_t {
        const char *code;
        struct nametable_t *nametable;
        struct lambda_template_t *lambda_templates;
        struct action_block_t *action_blocks;
        struct action_block_t *current_action_block;
        char *current_action;
    };
struct functious_compiler_t *make_functious_compiler();
struct token_t functious_compiler_get_token(struct functious_compiler_t *compiler);
int parse_int(const char *s,int s_len);
int functious_compiler_compile(struct functious_compiler_t *compiler,const char *code);
void print_version();
void print_help();
void compile_file(struct functious_compiler_t *compiler,const char *fname);
int main(int argc,char *argv[]);
typedef struct runtime_t runtime_t;
struct runtime_t {
        const struct nametable_t *nametable;
        const struct lambda_template_t *lambda_templates;
        const struct action_block_t *current_action_block;
        const char *current_action;
    };
typedef struct int_t int_t;
struct int_t {
        int i;
    };
typedef struct sym_t sym_t;
struct sym_t {
        int sym_i;
    };
typedef struct str_t str_t;
struct str_t {
        char *s;
    };
typedef struct fun_t fun_t;
struct fun_t {
        int type;
        // if type is FUN_TYPE_LAMBDA, allocate extra space for lambda...
    };
typedef struct obj_t obj_t;
struct obj_t {
        int type;
        // if type is OBJ_TYPE_SYMDICT, allocate extra space for object...
    };
typedef struct lambda_t lambda_t;
typedef struct value_t value_t;
struct lambda_t {
        const struct lambda_template_t template;
        struct value_t **upvals;
    };
typedef struct object_node_t object_node_t;
struct object_node_t {
        int sym_i;
        struct object_node *less;
        struct object_node *more;
    };
typedef struct object_t object_t;
struct object_t {
        struct object_node_t *nodes;
    };
struct value_t {
        int type;
        int refcount;
        // allocate extra space for actual value...
    };
#define VALUE_TYPE_NONE   0
#define VALUE_TYPE_INT    1
#define VALUE_TYPE_STR    2
#define VALUE_TYPE_SYM    3
#define VALUE_TYPE_FUN    4
#define VALUE_TYPE_OBJ    5
#define VALUE_TYPE_LIST   6
#define VALUE_TYPE_BOOL   7
#define FUN_TYPE_NONE          0
#define FUN_TYPE_LAMBDA        1
#define OBJ_TYPE_NONE          0
#define OBJ_TYPE_SYMDICT       1
#define INTERFACE 0
#define EXPORT_INTERFACE 0
#define LOCAL_INTERFACE 0
#define EXPORT
#define LOCAL static
#define PUBLIC
#define PRIVATE
#define PROTECTED
