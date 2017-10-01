/* This file was generated automatically by makeheader.c (see http://www.hwaci.com/sw/mkhdr/) */
#   define ACTION_BLOCK_ACTIONS_LEN 64
#   define GET_ACTION_DATA(action, T) *(T *)((action) + 1)
typedef struct action_block_t action_block_t;
struct action_block_t {
        char actions[ACTION_BLOCK_ACTIONS_LEN];
        struct action_block_t *next;
    };
typedef struct action_slice_t action_slice_t;
struct action_slice_t {
        const char *actions;
        int actions_len;

        struct action_slice_t *prev;
        struct action_slice_t *next;
    };
struct action_block_t *make_action_block();
struct action_slice_t *make_action_slice(const char *actions,int actions_len,struct action_slice_t *prev);
int get_action_stack_effect(char action);
const char *get_action_title(char action);
const char *get_action_keyword(char action);
char get_action_from_code(const char *code,int code_len);
int get_nameaction_from_code(const char *code,int code_len,char *ret_action,int *ret_prefix_len);
bool is_nameaction(char action);
bool is_varaction(char action);
bool action_is_visible(char action);
size_t get_action_size(char action);
void print_action(const char *action);
typedef struct name_entry_t name_entry_t;
void repr_action(int depth,const struct name_entry_t **var_names,const struct name_entry_t **upval_names,const char *action);
void print_action_slice(const struct action_slice_t *action_slice);
void repr_action_slice(int depth,const struct name_entry_t **var_names,const struct name_entry_t **upval_names,const struct action_slice_t *action_slice);
void prettyprint_action_slices_core(const struct action_slice_t *action_slice,int depth,int *n_actions,int *actions_size);
void prettyprint_action_slices(const struct action_slice_t *action_slice);
void prettyprint_action_blocks(const struct action_block_t *action_block);
#define BUILTIN "%"
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", "Comment", "Err", "True", "False", "Void", \
    "SetProp", "PopProp", "GetProp", "SetVar", "GetVar", "GetUpval", \
    "Dup", "Drop", "Swap", "Nip", "Tuck", "Over", "ThenElse", \
    \
    "Print", "PrintStack", "PrintVars", "PrintUpvals", "Breakpoint", "Assert", \
    "MakeObj", "MakeArray", "MakePair", "BreakPair", \
    "SetArray", "GetArray", "PopArray", "PushArrayFront", "PopArrayFront", "PushArrayBack", "PopArrayBack", "ArrayLength", "Concatenate", \
    \
    "EQ", "NE", "LT", "LE", "GE", "GT", \
    "Pos", "Neg", "Add", "Sub", "Mul", "Div", "Mod", "Pow", "Not", "And", "Or", \
    "IsInt", "IsStr", "IsSym", "IsLambda", "IsObj", "IsArray", \
    "IsPair", "IsBool", "IsErr", "IsVoid", "SourceInfo", \
    \
    "Str2Arr", "Arr2Str" \
};
#define ACTION_KEYWORDS { \
    "", "@", "", "", "", BUILTIN "err", BUILTIN "true", BUILTIN "false", BUILTIN "void", \
    "=.", "..", ".", "=", "", "", \
    BUILTIN "dup", BUILTIN "drop", BUILTIN "swap", BUILTIN "nip", BUILTIN "tuck", BUILTIN "over", "", \
    \
    BUILTIN "print", BUILTIN "printstack", BUILTIN "printvars", BUILTIN "printupvals", BUILTIN "breakpoint", BUILTIN "assert", \
    "$", "'", "=,,", ",,", \
    "=.'", ".'", "..'", "=<<", "<<", "=>>", ">>", BUILTIN "len", BUILTIN "concat", \
    \
    "==", "!=", "<", "<=", ">=", ">", \
    "+", "-", "++", "--", "**", "//", "%%", "^^", "!", "&&", "||", \
    BUILTIN "is_int", BUILTIN "is_str", BUILTIN "is_sym", BUILTIN "is_lambda", BUILTIN "is_obj", BUILTIN "is_arr", \
    BUILTIN "is_pair", BUILTIN "is_bool", BUILTIN "is_err", BUILTIN "is_void", "", \
    \
    BUILTIN "str2arr", BUILTIN "arr2str" \
};
#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, 0, 1, 1, 1, 1, \
    -1, 1, 0, -1, 1, 1, \
    1, -1, 0, -1, 1, 1, 0, \
    \
    -1, 0, 0, 0, 0, -1, \
    1, 1, -1, 1, \
    -2, -1, 0, -1, 1, -1, 1, 0, -1, \
    \
    -1, -1, -1, -1, -1, -1, \
    0, 0, -1, -1, -1, -1, -1, -1, 0, -1, -1, \
    0, 0, 0, 0, 0, 0, \
    0, 0, 0, 0, 0, \
    \
    0, 0 \
};
enum action_e {
        ACTION_NONE,
        ACTION_APPLY,       // @
        ACTION_MKLAMBDA,    // [...]
        ACTION_LITERAL,     // 123 "abc" `x
        ACTION_COMMENT,     // # comment
        ACTION_ERR,
        ACTION_TRUE,
        ACTION_FALSE,
        ACTION_VOID,

        ACTION_SETPROP,     // =.x
        ACTION_POPPROP,     // ..x
        ACTION_GETPROP,     // .x

        ACTION_SETVAR,      // =x
        ACTION_GETVAR,      // x
        ACTION_GETUPVAL,    // x

        ACTION_DUP,    // x -> x x
        ACTION_DROP,   // x ->
        ACTION_SWAP,   // x y -> y x
        ACTION_NIP,    // x y -> y
        ACTION_TUCK,   // x y -> y x y
        ACTION_OVER,   // x y -> x y x

        ACTION_THENELSE,    // ? : ;

        ACTION_PRINT,
        ACTION_PRINTSTACK,
        ACTION_PRINTVARS,
        ACTION_PRINTUPVALS,
        ACTION_BREAKPOINT,
        ACTION_ASSERT,

        ACTION_MKOBJ,         // $
        ACTION_MKARR,         // '
        ACTION_MKPAIR,        // =,,
        ACTION_BRKPAIR,       //  ,,
        ACTION_SETARR,        // =.'
        ACTION_GETARR,        //  .'
        ACTION_POPARR,        // ..'
        ACTION_FPUSHARR,      // =<<
        ACTION_FPOPARR,       //  <<
        ACTION_BPUSHARR,      // =>>
        ACTION_BPOPARR,       //  >>
        ACTION_LEN,
        ACTION_CONCAT,

        ACTION_EQ,           // ==
        ACTION_NE,           // !=
        ACTION_LT,           // <
        ACTION_LE,           // <=
        ACTION_GE,           // >=
        ACTION_GT,           // >

        ACTION_POS,          // +
        ACTION_NEG,          // -
        ACTION_ADD,          // ++
        ACTION_SUB,          // --
        ACTION_MUL,          // **
        ACTION_DIV,          // //
        ACTION_MOD,          // %%
        ACTION_POW,          // ^^
        ACTION_NOT,          // !
        ACTION_AND,          // &&
        ACTION_OR,           // ||

        ACTION_IS_INT,
        ACTION_IS_STR,
        ACTION_IS_SYM,
        ACTION_IS_LAMBDA,
        ACTION_IS_OBJ,
        ACTION_IS_ARR,
        ACTION_IS_PAIR,
        ACTION_IS_BOOL,
        ACTION_IS_ERR,
        ACTION_IS_VOID,
        ACTION_SRCINFO,

        ACTION_STR2ARR,
        ACTION_ARR2STR,

        ACTIONS
    };
typedef enum action_e action_e;
#define SYMACTION_RANGE_START (ACTION_SETPROP)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)
typedef struct lambda_template_t lambda_template_t;
struct lambda_template_t {
        struct action_slice_t *action_slices;

        // The upval_is are indices into *either* the parent's var_env or upval_env.
        // For a given upval_i, if upval_i < n_var_upvals then upval_i is an index into parent's vars.
        // If upval_i >= n_var_upvals then (upval_i - n_var_upvals) is an index into parent's upvals.
        int n_var_upvals;
        int n_upvals;
        int *upval_is;
        const struct name_entry_t **upval_names;

        int n_vars;
        const struct name_entry_t **var_names;
        struct lambda_template_t *next;
    };
struct lambda_template_t *make_lambda_template(struct action_slice_t *action_slices,int n_var_upvals,int n_upvals,int n_vars,struct lambda_template_t *next);
void print_lambda_template(const struct lambda_template_t *template);
typedef struct env_frame_node_t env_frame_node_t;
struct env_frame_node_t {
        const struct name_entry_t *name;
        struct env_frame_node_t *next;
    };
typedef struct env_node_t env_node_t;
struct env_node_t {
        // Each frame node has an implicit index according to its position
        // in the linked list. This means that the list needs to grow by having
        // nodes pushed onto the *back*, so that nodes' indices are constant.
        struct env_frame_node_t *frame_nodes;
        struct env_node_t *next;
    };
#   define LOCAL_STACK_TYPE_GLOBAL   0
#   define LOCAL_STACK_TYPE_PAREN    1
#   define LOCAL_STACK_TYPE_BRACKET  2
#   define LOCAL_STACK_TYPE_BRACE    3
#   define LOCAL_STACK_TYPE_THEN     4
#   define LOCAL_STACK_TYPE_ELSE     5
typedef struct local_stack_node_t local_stack_node_t;
struct local_stack_node_t {
        // Forms a linked list representing the local stacks of each scope.
        // E.g. after compiling "[x y z", compiler->local_stack->size will be 3,
        // and compiler->local_stack->action points to the action compiled from "x".
        // When compiling "]", compiler->local_stack is popped.
        int size;
        int min_size;
        int max_size;
        int type;

        struct local_stack_node_t *next;
    };
typedef struct code_stack_node_t code_stack_node_t;
struct code_stack_node_t {
        // action_slices points to the start of the linked list of slices.
        // current_action initially points to action_slices, and as actions are emitted
        // by the compiler, its actions_len grows. Whenever an action_block is pushed,
        // a new code_stack_node is pushed too.
        // Also, when exiting a [...], the parent's code stack jumps over the inner code.
        struct action_slice_t *action_slices;
        struct action_slice_t *current_action_slice;

        struct code_stack_node_t *next;
    };
struct env_frame_node_t *make_env_frame_node(const struct name_entry_t *name,struct env_frame_node_t *next);
struct env_node_t *make_env_node(struct env_node_t *next);
struct local_stack_node_t *make_local_stack_node(int type,struct local_stack_node_t *next);
struct code_stack_node_t *make_code_stack_node(struct code_stack_node_t *next);
void local_stack_set_size(struct local_stack_node_t *node,int new_size);
void local_stack_add_size(struct local_stack_node_t *node,int size);
int code_stack_push_action_slice(struct code_stack_node_t *code_stack,char *action,size_t action_size);
int env_len(struct env_node_t *node);
struct env_node_t *pop_env_node(struct env_node_t *node);
struct local_stack_node_t *pop_local_stack(struct local_stack_node_t *node);
struct code_stack_node_t *pop_code_stack(struct code_stack_node_t *node);
void print_env_frame_node(struct env_frame_node_t *node);
void print_local_stack(FILE *file,struct local_stack_node_t *node);
void prettyprint_env_frame_node(struct env_frame_node_t *node);
void prettyprint_env_node(struct env_node_t *node);
void prettyprint_local_stack(FILE *file,struct local_stack_node_t *node);
void prettyprint_code_stack(struct code_stack_node_t *node);
int env_frame_find(struct env_frame_node_t *node,const struct name_entry_t *name);
int env_find(struct env_node_t *node,const struct name_entry_t *name);
int env_frame_add(struct env_frame_node_t **node_ptr,const struct name_entry_t *name);
int env_add(struct env_node_t *node,const struct name_entry_t *name);
struct name_entry_t {
        int sym_i;
        const char *name;
    };
typedef struct nametable_node_t nametable_node_t;
struct nametable_node_t {
        char c;
        struct name_entry_t name;
        struct nametable_node_t *hit;
        struct nametable_node_t *miss;
    };
typedef struct nametable_t nametable_t;
struct nametable_t {
        struct nametable_node_t *nodes;
        int n_syms;
        const char **sym_names;
        size_t sym_names_size;
    };
#   define MIN_SYM_NAMES_SIZE 4
struct nametable_node_t *make_nametable_node(char c);
struct nametable_t *make_nametable();
void prettyprint_nametable(const struct nametable_t *table);
void prettyprint_nametable_node(const struct nametable_node_t *node,int depth);
void print_name_entry(FILE *file,const struct name_entry_t *name);
int nametable_add(struct nametable_t *table,const char *name,int name_len,struct nametable_node_t *node);
struct nametable_node_t *nametable_get(struct nametable_t *table,const char *name,int name_len);
typedef struct token_t token_t;
struct token_t {
        const char *code;
        int code_len;
    };
typedef struct functious_compiler_t functious_compiler_t;
struct functious_compiler_t {
        const char *filename;
        const char *code;
        const char *code_row;
        int code_row_i;
        struct nametable_t *nametable;
        struct lambda_template_t *lambda_templates;
        struct action_block_t *action_blocks;
        struct action_block_t *current_action_block;
        char *current_action;
        struct env_node_t *var_env;
        struct env_node_t *upval_env;
        struct local_stack_node_t *local_stack;
        struct code_stack_node_t *code_stack;
        int debug;
        int verbosity;
    };
#   define COMPILER_EXIT_CODE_OK                      0
#   define COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN     1
#   define COMPILER_EXIT_CODE_STACK_SIZES_DONT_MATCH  2
#   define COMPILER_EXIT_CODE_STACK_SIZE_NOT_ONE      3
#   define COMPILER_EXIT_CODE_MALFORMED_SYM           4
#   define COMPILER_EXIT_CODE_MALFORMED_INT           5
#   define COMPILER_EXIT_CODE_MALFORMED_NAME          6
#   define COMPILER_EXIT_CODE_MALFORMED_STR           7
#   define COMPILER_EXIT_CODE_COULDNT_FIND_VARIABLE   8
#   define COMPILER_EXIT_CODE_BLOCK_NOT_CLOSED        9
#   define COMPILER_EXIT_CODE_MEMORY_ERROR           10
#   define COMPILER_EXIT_CODES                       11
struct functious_compiler_t *make_functious_compiler();
int functious_compiler_new_global_env(struct functious_compiler_t *compiler);
void functious_compiler_load_code(struct functious_compiler_t *compiler,const char *code);
struct token_t functious_compiler_get_token(struct functious_compiler_t *compiler);
int parse_int(const char *code,int code_len,int *e);
int check_name(const char *code,int code_len);
char *parse_str(const char *code,int code_len);
void functious_compiler_print_exit_code(struct functious_compiler_t *compiler,int exit_code);
int functious_compiler_push_action(struct functious_compiler_t *compiler,char action,bool force_push_action_slice);
int functious_compiler_compile(struct functious_compiler_t *compiler,const char *code,const char *fname);
void print_version();
void print_help();
int nametable_test();
int test_picker();
int compile_file(struct functious_compiler_t *compiler,const char *fname);
int compile_stream(struct functious_compiler_t *compiler,FILE *stream);
int main(int argc,char *argv[]);
int fus_getline(FILE *f,char *s);
int fus_repl();
typedef struct runtime_stack_t runtime_stack_t;
struct runtime_stack_t {
        char *value;
        struct runtime_stack_t *next;
    };
typedef struct runtime_env_stack_t runtime_env_stack_t;
struct runtime_env_stack_t {
        int n_values;
        char **values;
        const struct name_entry_t **value_names;
        struct runtime_env_stack_t *next;
    };
typedef struct runtime_code_stack_t runtime_code_stack_t;
struct runtime_code_stack_t {

        // first action -- also determines the "type" of the code stack:
        // calling_action == NULL ---> global stack
        // *calling_action == ACTION_APPLY ---> lambda stack
        // *calling_action == ACTION_EMKARR ---> emkarr stack
        // ...etc
        const char *calling_action;

        const struct action_slice_t *action_slices;
        const char *action;
        struct runtime_code_stack_t *next;
    };
struct runtime_stack_t *make_runtime_stack(char *value,struct runtime_stack_t *next);
struct runtime_env_stack_t *make_runtime_env_stack(int n_values,struct runtime_env_stack_t *next);
struct runtime_code_stack_t *make_runtime_code_stack(const char *calling_action,const struct action_slice_t *action_slices,struct runtime_code_stack_t *next);
struct runtime_stack_t *pop_runtime_stack(struct runtime_stack_t *stack);
struct runtime_env_stack_t *pop_runtime_env_stack(struct runtime_env_stack_t *stack);
struct runtime_code_stack_t *pop_runtime_code_stack(struct runtime_code_stack_t *stack);
void prettyprint_runtime_stack(struct runtime_stack_t *stack);
void prettyprint_runtime_env_stack(struct runtime_env_stack_t *stack);
void prettyprint_runtime_code_stack(struct runtime_code_stack_t *stack);
void repr_runtime_stack(int depth,struct runtime_stack_t *stack);
typedef struct runtime_t runtime_t;
struct runtime_t {
        int code_row_i;
        int debug;
        int verbosity;
        const struct nametable_t *nametable;
        struct runtime_code_stack_t *code_stack;
        struct runtime_env_stack_t *var_env;
        struct runtime_env_stack_t *upval_env;
        struct runtime_stack_t *stack;
    };
struct runtime_t *make_runtime(functious_compiler_t *compiler);
int runtime_call_global_action_slice(struct runtime_t *runtime,struct action_slice_t *action_slices,struct env_node_t *compiler_var_env);
int runtime_call_action_slice(struct runtime_t *runtime,const char *calling_action,struct action_slice_t *action_slice);
typedef struct lambda_t lambda_t;
int runtime_call(struct runtime_t *runtime,const char *calling_action,struct lambda_t *lambda);
int runtime_run(struct runtime_t *runtime);
int runtime_inc_action(struct runtime_t *runtime);
int runtime_step(struct runtime_t *runtime);
typedef struct fus_state_stack_entry_t fus_state_stack_entry_t;
struct fus_state_stack_entry_t {
        char *value;
    };
typedef struct fus_state_stack_t fus_state_stack_t;
struct fus_state_stack_t {
        int n_entries; /* number of active entries */
        int entries_size; /* number of entries allocated */
        struct fus_state_stack_entry_t *entries;
    };
void fus_init_state_stack(struct fus_state_stack_t *stack);
void fus_cleanup_state_stack(struct fus_state_stack_t *stack);
void fus_init_state_stack_entry(struct fus_state_stack_entry_t *entry);
void fus_cleanup_state_stack_entry(struct fus_state_stack_entry_t *entry);
int fus_resize_state_stack(struct fus_state_stack_t *stack,int new_n_entries);
void fus_state_stack_entry_get(struct fus_state_stack_entry_t *entry,char **value_ptr);
void fus_state_stack_entry_set(struct fus_state_stack_entry_t *entry,char *value);
void fus_state_stack_get(struct fus_state_stack_t *stack,int i,char **value_ptr);
void fus_state_stack_set(struct fus_state_stack_t *stack,int i,char *value);
int fus_state_stack_push(struct fus_state_stack_t *stack,char *value);
int fus_state_stack_pop(struct fus_state_stack_t *stack,char **value_ptr);
void fus_print_state_stack(FILE *file,struct fus_state_stack_t *stack);
typedef struct fus_state_env_entry_t fus_state_env_entry_t;
struct fus_state_env_entry_t {
        struct name_entry_t *name;
        char *value;
    };
typedef struct fus_state_env_t fus_state_env_t;
struct fus_state_env_t {
        int n_entries; /* number of active entries */
        int entries_size; /* number of entries allocated */
        struct fus_state_env_entry_t *entries;
    };
void fus_init_state_env(struct fus_state_env_t *env);
void fus_cleanup_state_env(struct fus_state_env_t *env);
void fus_init_state_env_entry(struct fus_state_env_entry_t *entry);
void fus_cleanup_state_env_entry(struct fus_state_env_entry_t *entry);
int fus_resize_state_env(struct fus_state_env_t *env,int new_n_entries);
void fus_print_state_env(FILE *file,struct fus_state_env_t *env);
typedef struct fus_state_t fus_state_t;
struct fus_state_t {
        FILE *stderr;
        struct nametable_t *nametable;
        struct fus_state_stack_t stack;
        struct fus_state_env_t var_env;
        struct fus_state_env_t upval_env;

        int errors;
        const char *last_error;

        // some kind of stats object...
    };
void fus_init_state(struct fus_state_t *state,FILE *stderr,struct nametable_t *nametable);
void fus_cleanup_state(struct fus_state_t *state);
void fus_print_state(struct fus_state_t *state,FILE *file);
void fus_state_error(struct fus_state_t *state,const char *caller,const char *error);
void fus_state_error_caller(struct fus_state_t *state,const char *caller);
void fus_state_reset_errors(struct fus_state_t *state);
const char *fus_state_pop_last_error(struct fus_state_t *state);
int fus_state_assert_stack_size(struct fus_state_t *state,const char *caller,int size);
int fus_state_push(struct fus_state_t *state,char *value);
int fus_state_pop(struct fus_state_t *state,char **value_ptr);
int fus_state_dup(struct fus_state_t *state);
int fus_state_drop(struct fus_state_t *state);
int fus_state_swap(struct fus_state_t *state);
int fus_state_push_int(struct fus_state_t *state,int i);
int fus_state_pop_int(struct fus_state_t *state,int *i);
int ternbool_eq(int x,int y);
int ternbool_ne(int x,int y);
int ternbool_not(int x);
int ternbool_and(int x,int y);
int ternbool_or(int x,int y);
enum value_e {
        // First byte is: 00DDTTTT
        // T - type
        // D - data (bool value, whether int is big, etc)
        VALUE_TYPE_VOID,
        VALUE_TYPE_ERR,
        VALUE_TYPE_BOOL,
        VALUE_TYPE_INT,
        VALUE_TYPE_SYM,
        VALUE_TYPE_PAIR,
        VALUE_TYPE_OBJ,
        VALUE_TYPE_ARR,
        VALUE_TYPE_LAMBDA,
        VALUE_TYPE_STR,
        VALUE_TYPES
    };
typedef enum value_e value_e;
#   define VALUE_HEADER_MASK_TYPE   0x0f
#   define VALUE_HEADER_MASK_DATA1  0x10
#   define VALUE_HEADER_MASK_DATA2  0x20
#   define GET_VALUE_HEADER(value) (*(value))
#   define GET_VALUE_TYPE(value) (*(value) & VALUE_HEADER_MASK_TYPE)
extern const int VALUE_REFCOUNT_OFFSET;
#   define GET_VALUE_REFCOUNT(value) (*(int *)((value) + VALUE_REFCOUNT_OFFSET))
extern const int VALUE_PAYLOAD_OFFSET;
#   define GET_VALUE_PAYLOAD(value, T) ((T *)((value) + VALUE_PAYLOAD_OFFSET))
#   define GET_VALUE_DATA1(value)   (GET_VALUE_HEADER(value) & VALUE_HEADER_MASK_DATA1)
#   define GET_VALUE_DATA2(value)   (GET_VALUE_HEADER(value) & VALUE_HEADER_MASK_DATA2)
#   define GET_VALUE_BOOL(value)    GET_VALUE_DATA1(value)
typedef union int_t int_t;
typedef struct bigint_t bigint_t;
union int_t {
        int i;
        struct bigint_t *bigint;
    };
#   define GET_VALUE_INT(value)     GET_VALUE_PAYLOAD(value, union int_t)
typedef struct sym_t sym_t;
struct sym_t {
        struct name_entry_t *name;
    };
#   define GET_VALUE_SYM(value)     GET_VALUE_PAYLOAD(value, struct sym_t)
typedef struct pair_t pair_t;
struct pair_t {
        char *tos;
        char *nos;
    };
#   define GET_VALUE_PAIR(value)    GET_VALUE_PAYLOAD(value, struct pair_t)
typedef struct obj_t obj_t;
typedef struct obj_item_t obj_item_t;
struct obj_t {
        int n_items;
        struct obj_item_t *items;
    };
#   define GET_VALUE_OBJ(value)     GET_VALUE_PAYLOAD(value, struct obj_t)
typedef struct arr_t arr_t;
struct arr_t {
        char **values;
        int n_values;

        /*
            The section of memory enclosed by the arr's 'start' and 'end' indices
            represents the actual array as seen by Functious.
            The sections of memory on either side (from index 0 to start, and from
            end - 1 to n_values - 1) must contain NULLs.

            This allows us to push/pop from either end of the array without always
            needing to reallocate memory.

            THE EXTERNAL INTERFACE:
                int init_arr(arr, n_values); // n_values passed to arr_hint below
                int cleanup_arr(arr);
                int arr_hint(arr, n_values); // n_values is just a hint about how many elements will be used
                int arr_len(arr);
                int arr_push_l(arr, value);
                int arr_push_r(arr, value);
                int arr_push_many_l(arr, values, n_values);
                int arr_push_many_r(arr, values, n_values);
                int arr_pop_l(arr, value);
                int arr_pop_r(arr, value);
                value arr_get(arr, index);
                int arr_set(arr, index, value);
                int arr_concat(arr0, arr1); // modifies arr0, concatenating arr1 onto it

                // the following (and perhaps other arr functions) should be unsafe, or
                // have unsafe versions, so we can separate bounds checking from the actions
                // themselves:
                int arr_dup(arr);
                int arr_drop(arr);
                int arr_swap(arr);
                int arr_nip(arr);
                int arr_tuck(arr);
                int arr_over(arr);

        int start;
        int end;

        */

        /*
            TODO: SLICES

            arr objects form doubly-linked lists, with all nodes in the list sharing
            the same 'values' pointer.

            The first arr in the list (the "most prev" one) is considered the owner
            of the shared pointer.
            The others may be referred to as "slices".

            The section of memory enclosed by the owner's 'start' and 'end' indices
            represents the actual array as seen by Functious.
            The sections of memory on either side (from index 0 to start, and from
            end - 1 to n_values - 1) must contain NULLs.

            The 'start's and 'end's of the slices (the non-owner arrs in the list)
            must all fall within the owner's 'start' and 'end'.

            If any slice wants to modify the shared memory, it must make its own
            copy of the data and "unhook" itself from the linked list, becoming an
            owner comprising a singleton linked list.

            If the owner wants to modify the shared memory, or when the owner is
            about to be freed, all the slices must make their own copies of the data
            and unhook from the list, becoming owners comprising singleton lists.
            (The original list is "disbanded".)

        struct arr_t *prev;
        struct arr_t *next;

        */
    };
#   define GET_VALUE_ARR(value)     GET_VALUE_PAYLOAD(value, struct arr_t)
struct lambda_t {
        const struct lambda_template_t *template;
        char **upvals;
    };
#   define GET_VALUE_LAMBDA(value)  GET_VALUE_PAYLOAD(value, struct lambda_t)
typedef struct str_t str_t;
struct str_t {
        char *s;
    };
#   define GET_VALUE_STR(value)     GET_VALUE_PAYLOAD(value, struct str_t)
#   define SET_VALUE_TRUE(value)    (GET_VALUE_HEADER(value) |= VALUE_HEADER_MASK_DATA1)
#   define SET_VALUE_FALSE(value)   (GET_VALUE_HEADER(value) &= ~VALUE_HEADER_MASK_DATA1)
#   define VALUE_IS(value, type) ((value) != NULL && GET_VALUE_TYPE(value) == type)
#   define VALUE_IS_VOID(value)    VALUE_IS(value, VALUE_TYPE_VOID)
#   define VALUE_IS_ERR(value)     VALUE_IS(value, VALUE_TYPE_ERR)
#   define VALUE_IS_BOOL(value)    VALUE_IS(value, VALUE_TYPE_BOOL)
#   define VALUE_IS_INT(value)     VALUE_IS(value, VALUE_TYPE_INT)
#   define VALUE_IS_SYM(value)     VALUE_IS(value, VALUE_TYPE_SYM)
#   define VALUE_IS_PAIR(value)    VALUE_IS(value, VALUE_TYPE_PAIR)
#   define VALUE_IS_OBJ(value)     VALUE_IS(value, VALUE_TYPE_OBJ)
#   define VALUE_IS_ARR(value)     VALUE_IS(value, VALUE_TYPE_ARR)
#   define VALUE_IS_LAMBDA(value)  VALUE_IS(value, VALUE_TYPE_LAMBDA)
#   define VALUE_IS_STR(value)     VALUE_IS(value, VALUE_TYPE_STR)
#   define VALUE_IS_TRUE(value)    (VALUE_IS(value, VALUE_TYPE_BOOL) && GET_VALUE_BOOL(value))
#   define VALUE_IS_FALSE(value)   (VALUE_IS(value, VALUE_TYPE_BOOL) && !GET_VALUE_BOOL(value))
size_t get_value_type_size(int type);
size_t get_value_size(char *value);
void attach_value(char *value);
void detach_value(char *value);
int sym_eq(const sym_t *sym0,const sym_t *sym1);
int init_lambda(struct lambda_t *lambda,const struct lambda_template_t *template);
int lambda_eq(const lambda_t *lambda0,const lambda_t *lambda1);
int pair_eq(const pair_t *pair0,const pair_t *pair1);
struct obj_item_t {
        // value can be NULL as a result of "..x" operator, but we
        // basically expect to put a new value back in right away...
        const struct name_entry_t *name;
        char *value;
    };
struct obj_t *make_obj(int n_items);
int init_obj(struct obj_t *obj,int n_items);
char *obj_get(struct obj_t *obj,const struct name_entry_t *name);
int obj_set(struct obj_t *obj,const struct name_entry_t *name,char *value);
int obj_eq(const obj_t *obj0,const obj_t *obj1);
int arr_resize(struct arr_t *arr,int n_values,bool shift);
int arr_push_l(struct arr_t *arr,char *value);
int arr_push_r(struct arr_t *arr,char *value);
char *arr_pop_l(struct arr_t *arr);
char *arr_pop_r(struct arr_t *arr);
int arr_dup(struct arr_t *arr);
int arr_drop(struct arr_t *arr);
int arr_swap(struct arr_t *arr);
int arr_nip(struct arr_t *arr);
int arr_tuck(struct arr_t *arr);
int arr_over(struct arr_t *arr);
struct arr_t *make_arr(int n_values);
int init_arr(struct arr_t *arr,int n_values);
char *arr_get(struct arr_t *arr,int i);
int arr_len(struct arr_t *arr);
int arr_set(struct arr_t *arr,int i,char *value);
int arr_concat(struct arr_t *arr0,struct arr_t *arr1);
int arr_eq(const arr_t *arr0,const arr_t *arr1);
struct bigint_t {
        // Placeholder for now
        int i;
    };
int int_eq(const int_t *ii0,const int_t *ii1);
int int_lt(const int_t *ii0,const int_t *ii1);
int int_gt(const int_t *ii0,const int_t *ii1);
int int_le(const int_t *ii0,const int_t *ii1);
int int_ge(const int_t *ii0,const int_t *ii1);
int int_pos(const int_t *ii);
int int_neg(const int_t *ii);
int int_add(const int_t *ii0,const int_t *ii1);
int int_sub(const int_t *ii0,const int_t *ii1);
int int_mul(const int_t *ii0,const int_t *ii1);
int int_div(const int_t *ii0,const int_t *ii1);
int int_mod(const int_t *ii0,const int_t *ii1);
int int_pow(const int_t *ii0,const int_t *ii1);
int str_len(const str_t *ss);
int str_eq(const str_t *ss0,const str_t *ss1);
char *make_value_void();
char *make_value_err();
char *make_value_bool(int b);
char *make_value_int(int i);
char *make_value_sym(struct name_entry_t *name);
char *make_value_pair(char *tos,char *nos);
char *make_value_obj(int n_items);
char *make_value_arr(int n_values);
char *make_value_lambda(const struct lambda_template_t *template);
char *make_value_str(const char *s);
int get_new_depth(int depth);
void print_tabs(int depth);
void print_break(int depth);
void print_separator(int depth);
void print_int(const union int_t *ii);
void repr_int(const union int_t *ii);
void print_sym(const struct sym_t *sym);
void repr_sym(const struct sym_t *sym);
void print_pair(const struct pair_t *pair);
void repr_pair(int depth,const struct pair_t *pair);
void print_obj(const struct obj_t *obj);
void repr_obj(int depth,const struct obj_t *obj);
void print_arr(const struct arr_t *arr);
void repr_arr(int depth,const struct arr_t *arr);
void print_lambda(const struct lambda_t *lambda);
void repr_lambda(int depth,const struct lambda_t *lambda);
void print_str(const struct str_t *ss);
void repr_str(const struct str_t *ss);
void print_value(const char *value);
void repr_value(int depth,const char *value);
int value_eq(const char *v0,const char *v1);
char *copy_value(char *value);
#define FUNCTIOUS_VERSION_MAJOR 0
#define FUNCTIOUS_VERSION_MINOR 0
#define FUNCTIOUS_VERSION_PATCH 0
#define _STR(x) #x
#define STR(x) _STR(x)
#define MAKE_VERSION_STRING(x, y, z) ("v" STR(x) "." STR(y) "." STR(z))
#define FUNCTIOUS_VERSION MAKE_VERSION_STRING(FUNCTIOUS_VERSION_MAJOR, FUNCTIOUS_VERSION_MINOR, FUNCTIOUS_VERSION_PATCH)
#define INTERFACE 0
#define EXPORT_INTERFACE 0
#define LOCAL_INTERFACE 0
#define EXPORT
#define LOCAL static
#define PUBLIC
#define PRIVATE
#define PROTECTED
