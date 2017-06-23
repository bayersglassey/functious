
#include "includes.h"
#include "../util/util.h"
#include "../util/string_utils.h"



/*******************
 * LAMBDA_TEMPLATE *
 *******************/

#if INTERFACE
    struct lambda_template_t {
        struct action_slice_t *action_slices;

        // The upvals are indices into *either* the parent's var_env or upval_env.
        // For a given upval, if upval < n_var_upvals then upval is an index into parent's vars.
        // If upval >= n_var_upvals then (upval - n_var_upvals) is an index into parent's upvals.
        int n_var_upvals;
        int n_upvals;
        int *upvals;

        int n_vars;
        struct lambda_template_t *next;
    };
#endif

struct lambda_template_t *make_lambda_template(struct action_slice_t *action_slices, int n_var_upvals, int n_upvals, int n_vars, struct lambda_template_t *next){
    struct lambda_template_t *template = malloc(sizeof(*template));
    if(template == NULL)return NULL;
    template->action_slices = action_slices;
    template->n_var_upvals = n_var_upvals;
    template->n_upvals = n_upvals;
    template->n_vars = n_vars;
    template->next = next;
    int *upvals = template->upvals = malloc(sizeof(*upvals) * n_upvals);
    if(n_upvals > 0 && upvals == NULL)goto err;
    for(int i=0; i<n_upvals; i++)upvals[i] = -1;
    return template;
err:
    // free template
    return NULL;
}

void print_lambda_template(struct lambda_template_t *template){
    printf("LambdaTemplate");
    if(template == NULL){printf(" NULL"); return;}

    /*
    printf(" <");
    print_action_slice(template->action_slices);
    printf(">");
    */

    int n_var_upvals = template->n_var_upvals;
    int n_upvals = template->n_upvals;
    int n_vars = template->n_vars;
    int *upvals = template->upvals;
    printf(" n_vars=%i upvals=(", n_vars);
    for(int upval_i = 0; upval_i < n_upvals; upval_i++){
        int upval = upvals[upval_i];
        if(upval_i > 0)printf(" ");
        if(upval < n_var_upvals)printf("var #%i", upval);
        else printf("upval #%i", upval - n_var_upvals);
    }
    printf(")");
}



/*******************************
 * ENVIRONMENT AND LOCAL STACK *
 *******************************/

#if INTERFACE

    // An environment is a stack of frames.
    // A frame is a stack of sym_i.

    struct env_frame_node_t {
        const struct sym_t *sym;
        struct env_frame_node_t *next;
    };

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
    struct local_stack_node_t {
        // Forms a linked list representing the local stacks of each scope.
        // E.g. after compiling "[x y z", compiler->local_stack->size will be 3,
        // and compiler->local_stack->action points to the action compiled from "x".
        // When compiling "]", compiler->local_stack is popped.
        int size;
        int type;

        struct local_stack_node_t *next;
    };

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
#endif

struct env_frame_node_t *make_env_frame_node(const struct sym_t *sym, struct env_frame_node_t *next){
    struct env_frame_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->sym = sym;
    node->next = next;
    return node;
}
struct env_node_t *make_env_node(struct env_node_t *next){
    struct env_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->frame_nodes = NULL;
    node->next = next;
    return node;
}
struct local_stack_node_t *make_local_stack_node(int type, struct local_stack_node_t *next){
    struct local_stack_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->type = type;
    node->size = 0;
    node->next = next;
    return node;
}
struct code_stack_node_t *make_code_stack_node(struct code_stack_node_t *next){
    struct code_stack_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->action_slices = NULL;
    node->current_action_slice = NULL;
    node->next = next;
    return node;
}

int code_stack_push_action_slice(struct code_stack_node_t *code_stack, char *action, size_t action_size){
    struct action_slice_t *new_action_slice = make_action_slice(action, action_size, code_stack->current_action_slice);
    if(new_action_slice == NULL)return -1;
    if(code_stack->current_action_slice == NULL)code_stack->action_slices = new_action_slice;
    else code_stack->current_action_slice->next = new_action_slice;
    code_stack->current_action_slice = new_action_slice;
    return 0;
}

int env_len(struct env_node_t *node){
    if(node == NULL)return 0;
    int len = 0;
    struct env_frame_node_t *frame_node = node->frame_nodes;
    while(frame_node != NULL){
        frame_node = frame_node->next;
        len++;
    }
    return len;
}

struct env_node_t *pop_env_node(struct env_node_t *node){
    if(node == NULL)return NULL;
    struct env_node_t *next = node->next;
    // free node
    return next;
}
struct local_stack_node_t *pop_local_stack(struct local_stack_node_t *node){
    if(node == NULL)return NULL;
    struct local_stack_node_t *next = node->next;
    // free node
    return next;
}
struct code_stack_node_t *pop_code_stack(struct code_stack_node_t *node){
    if(node == NULL)return NULL;
    struct code_stack_node_t *next = node->next;
    // free node
    return next;
}

void print_env_frame_node(struct env_frame_node_t *node){
    printf("Node");
    if(node == NULL){printf(" NULL"); return;}
    printf(" ");
    print_sym(node->sym);
}
void print_local_stack(struct local_stack_node_t *node){
    printf("Local Stack");
    if(node == NULL){printf(" NULL"); return;}
    switch(node->type){
        case LOCAL_STACK_TYPE_GLOBAL: printf(" Global"); break;
        case LOCAL_STACK_TYPE_PAREN: printf(" Paren"); break;
        case LOCAL_STACK_TYPE_BRACKET: printf(" Bracket"); break;
        case LOCAL_STACK_TYPE_BRACE: printf(" Brace"); break;
        default: printf(" Unknown"); break;
    }
    printf(" (%i)", node->size);
}

void prettyprint_env_frame_node(struct env_frame_node_t *node){
    printf("  Env Frame:\n");
    while(node != NULL){
        printf("    ");
        print_env_frame_node(node);
        printf("\n");
        node = node->next;
    }
}
void prettyprint_env_node(struct env_node_t *node){
    printf("Environment:\n");
    while(node != NULL){
        prettyprint_env_frame_node(node->frame_nodes);
        node = node->next;
    }
}
void prettyprint_local_stack(struct local_stack_node_t *node){
    printf("Local Stacks:\n");
    while(node != NULL){
        printf("  ");
        print_local_stack(node);
        printf("\n");
        node = node->next;
    }
}
void prettyprint_code_stack(struct code_stack_node_t *node){
    printf("Code Stacks:\n");
    while(node != NULL){
        printf("  Code Stack:\n");
        struct action_slice_t *action_slice = node->action_slices;
        while(action_slice != NULL){
            printf("    ");
            print_action_slice(action_slice);
            printf("\n");
            action_slice = action_slice->next;
        }
        node = node->next;
    }
}

int env_frame_find(struct env_frame_node_t *node, const struct sym_t *sym){
    // Returns the index of the node with the given sym_i,
    // or returns -1 if not found
    int sym_i = sym->sym_i;
    int node_i = 0;
    while(node != NULL){
        if(node->sym->sym_i == sym_i)return node_i;
        node = node->next;
        node_i++;
    }
    return -1;
}
int env_find(struct env_node_t *node, const struct sym_t *sym){
    return env_frame_find(node->frame_nodes, sym);
}

int env_frame_add(struct env_frame_node_t **node_ptr, const struct sym_t *sym){
    // Searches *node_ptr for sym_i, pushing a new node onto the
    // back of the list if not found.
    // Returns the index of the found/created node, or -1 on (memory) error
    struct env_frame_node_t *node;
    int sym_i = sym->sym_i;
    int node_i = 0;
    while(node = *node_ptr, node != NULL){
        if(node->sym->sym_i == sym_i)return node_i;
        node_ptr = &node->next;
        node_i++;
    }

    node = make_env_frame_node(sym, NULL);
    if(node == NULL)return -1;

    *node_ptr = node;
    return node_i;
}
int env_add(struct env_node_t *node, const struct sym_t *sym){
    return env_frame_add(&node->frame_nodes, sym);
}


/*************
 * NAMETABLE *
 *************/

#if INTERFACE
    struct nametable_node_t {
        char c;
        struct sym_t sym;
        struct nametable_node_t *hit;
        struct nametable_node_t *miss;
    };

    struct nametable_t {
        struct nametable_node_t *nodes;
        int n_syms;
        const char **sym_names;
        size_t sym_names_size;
    };

#   define MIN_SYM_NAMES_SIZE 4

#endif

struct nametable_node_t *make_nametable_node(char c){
    struct nametable_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->c = c;
    node->sym.sym_i = -1;
    node->sym.name = NULL;
    node->hit = NULL;
    node->miss = NULL;
    return node;
}

struct nametable_t *make_nametable(){
    struct nametable_t *nametable = malloc(sizeof(*nametable));
    if(nametable == NULL)return NULL;
    nametable->nodes = NULL;
    nametable->n_syms = 0;
    nametable->sym_names = NULL;
    nametable->sym_names_size = 0;
    return nametable;
}

void prettyprint_nametable(const struct nametable_t *table){
    printf("Nametable:\n");
    prettyprint_nametable_node(table->nodes, 0);
}

void prettyprint_nametable_node(const struct nametable_node_t *node, int depth){
    while(node != NULL){
        int i;
        if(node == NULL)return;

        for(i = 0; i < depth; i++)printf("  ");

        printf("-");
        if(node->c != '\0')printf(" <%c>", node->c);
        if(node->sym.sym_i >= 0)printf(" (%i)", node->sym.sym_i);
        printf("\n");

        prettyprint_nametable_node(node->hit, depth + 1);
        node = node->miss;
    }
}

int nametable_add(struct nametable_t *table, const char *name, int name_len, struct nametable_node_t *node){

    // When you already know name is *not* in the table, this is
    // how you add it.
    // Updates table->sym_names, table->sym_names_size, table->n_syms
    // Sets node->sym
    // Returns 0 on success, -1 on memory error

    int sym_i = table->n_syms;
    int i;

    if(sym_i >= table->sym_names_size){

        // Increase table's list of symbol names

        size_t new_sym_names_size = INT_MAX(table->sym_names_size * 2, MIN_SYM_NAMES_SIZE);

        const char **new_sym_names = realloc(table->sym_names, sizeof(*new_sym_names) * new_sym_names_size);
        if(new_sym_names == NULL)return -1;

        for(i = table->sym_names_size; i < new_sym_names_size; i++)new_sym_names[i] = NULL;
        table->sym_names_size = new_sym_names_size;
        table->sym_names = new_sym_names;
    }

    node->sym.name = strndup(name, name_len);
    if(node->sym.name == NULL)return -1;
    table->sym_names[sym_i] = node->sym.name;
    table->n_syms++;

    node->sym.sym_i = sym_i;
    return 0;
}

struct nametable_node_t *nametable_get(struct nametable_t *table, const char *name, int name_len){

    // If the nametable's names are null-temrinated, they use an extra node, which
    // is vaguely wasteful.
    // On the other hand, it allows us to use the empty string as a name, which might
    // be useful.
    #define NAMETABLE_NAMES_NULL_TERMINATED 1

    #if NAMETABLE_NAMES_NULL_TERMINATED
        #define AT_END_OF_NAME(name_i, name_len) (name_i) >= (name_len)
    #else
        #define AT_END_OF_NAME(name_i, name_len) (name_i)+1 >= (name_len)
    #endif

    struct nametable_node_t **node_ptr = &table->nodes;
    int name_i = 0;
    while(1){
        #if NAMETABLE_NAMES_NULL_TERMINATED
            char c = (name_i >= name_len)? '\0' : name[name_i];
        #else
            char c = name[name_i];
        #endif
        struct nametable_node_t *node = *node_ptr;
        if(node == NULL){
            node = make_nametable_node(c);
            if(node == NULL)return NULL;
            *node_ptr = node;
            if(AT_END_OF_NAME(name_i, name_len)){
                if(nametable_add(table, name, name_len, node))return NULL;
                return node;
            }
            node_ptr = &node->hit;
            name_i++;
        }else if(node->c == c){
            if(AT_END_OF_NAME(name_i, name_len))return node;
            node_ptr = &node->hit;
            name_i++;
        }else{
            node_ptr = &node->miss;
        }
    }
}


/*********
 * TOKEN *
 *********/

#if INTERFACE
    struct token_t {
        const char *code;
        int code_len;
    };
#endif



/**********************
 * FUNCTIOUS_COMPILER *
 **********************/

#if INTERFACE
    struct functious_compiler_t {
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
#endif

struct functious_compiler_t *make_functious_compiler(){
    struct functious_compiler_t *compiler = malloc(sizeof(*compiler));
    if(compiler == NULL)goto err;
    struct action_block_t *action_block = make_action_block();
    if(action_block == NULL)goto err;
    struct env_node_t *var_env = make_env_node(NULL);
    if(var_env == NULL)goto err;
    struct env_node_t *upval_env = make_env_node(NULL);
    if(upval_env == NULL)goto err;
    struct local_stack_node_t *local_stack = make_local_stack_node(LOCAL_STACK_TYPE_GLOBAL, NULL);
    if(local_stack == NULL)goto err;
    struct code_stack_node_t *code_stack = make_code_stack_node(NULL);
    if(code_stack == NULL)goto err;
    compiler->code = NULL;
    compiler->code_row = NULL;
    compiler->code_row_i = 0;
    compiler->nametable = make_nametable();
    compiler->lambda_templates = NULL;
    compiler->action_blocks = action_block;
    compiler->current_action_block = action_block;
    compiler->current_action = action_block->actions;
    compiler->var_env = var_env;
    compiler->upval_env = upval_env;
    compiler->local_stack = local_stack;
    compiler->code_stack = code_stack;
    compiler->debug = 0;
    compiler->verbosity = 0;
    return compiler;
err:
    // free compiler, action_block, var_env, upval_env
    return NULL;
}

struct token_t functious_compiler_get_token(struct functious_compiler_t *compiler){
    struct token_t token;
    const char *code = compiler->code;
    int code_len = 0;
    char c;

    #define COMMENT_TOKENS 1

    /* eat whitespace and comments */
    while(1){
        while(c = *code, c != '\0' && isspace(c)){
            if(c == '\n'){
                compiler->code_row = code+1;
                compiler->code_row_i++;
            }
            code++;
        }
        c = *code;
        #if COMMENT_TOKENS
            break;
        #else
            if(c == '#'){
                while(c = *code, c != '\0' && c != '\n')code++;
            }else{
                break;
            }
        #endif
    }

    c = code[code_len];
    if(c == '\0'){
    }
    #if COMMENT_TOKENS
        else if(c == '#'){
            while(c = code[code_len], c != '\0' && c != '\n')code_len++;
        }
    #endif
    else if(c == '"'){
        code_len++;
        while(1){
            if(code[code_len] == '\\'){
                code_len++;
                if(code[code_len] != '\0')code_len++;
                continue;
            }
            if(code[code_len] == '\0')break;
            if(code[code_len] == '"'){code_len++; break;}
            code_len++;
        }
    }else if(strchr("()[]{}|", c) != NULL){
        code_len++;
    }else{
        while(c = code[code_len], c != '\0' && isgraph(c) && strchr("()[]{}|", c) == NULL)code_len++;
    }

    compiler->code = code + code_len;
    token.code = code;
    token.code_len = code_len;
    return token;
}

int parse_int(const char *code, int code_len){
    int n = 0;
    int code_i;
    for(code_i = 0; code_i < code_len; code_i++){
        n = n * 10 + (code[code_i] - '0');
    }
    return n;
}

char *parse_str(const char *code, int code_len){
    char *s0 = malloc(code_len+1);
    char *s = s0;
    int code_i;
    for(code_i = 0; code_i < code_len; code_i++){
        char c = code[code_i];
        if(c=='\\'){
            code_i++;
            char c2 = code[code_i];
            if(c2 == 'a')*s = '\a';
            else if(c2 == 'b')*s = '\b';
            else if(c2 == 'f')*s = '\f';
            else if(c2 == 'n')*s = '\n';
            else if(c2 == 'r')*s = '\r';
            else if(c2 == 't')*s = '\t';
            else if(c2 == 'v')*s = '\v';
            else if(c2 == '\\')*s = '\\';
            else if(c2 == '\'')*s = '\'';
            else if(c2 == '"')*s = '"';
            else if(c2 == '0')*s = '\0';
            // Not implemented, but easy enough: octal, binary, hex, unicode, etc
            else{
                // Should we throw an error here?
                // How would this function report errors?
                // Anyway for now we do nothing.
            }
        }else{
            *s = c;
        }
        s++;
    }
    *s = '\0';
    return s0;
}

int functious_compiler_push_action(struct functious_compiler_t *compiler, char action, bool force_push_action_slice){
    struct code_stack_node_t *code_stack = compiler->code_stack;

    size_t action_size = get_action_size(action);
    if(compiler->current_action + action_size > compiler->current_action_block->actions + ACTION_BLOCK_ACTIONS_LEN){
        struct action_block_t *new_action_block = make_action_block();
        if(new_action_block == NULL)return -1;
        compiler->current_action_block->next = new_action_block;
        compiler->current_action_block = new_action_block;
        compiler->current_action = new_action_block->actions;

        RET_IF_LTZ(code_stack_push_action_slice(code_stack, compiler->current_action, 0));
        force_push_action_slice = false;
    }

    if(force_push_action_slice || code_stack->current_action_slice == NULL)RET_IF_LTZ(code_stack_push_action_slice(code_stack, compiler->current_action, 0));
    code_stack->current_action_slice->actions_len += action_size;

    *compiler->current_action = action;
    compiler->current_action += action_size;
    return 0;
}

void functious_compiler_load_code(struct functious_compiler_t *compiler, const char *code){
    compiler->code = code;
    compiler->code_row = code;
    compiler->code_row_i = 0;
}

int functious_compiler_compile(struct functious_compiler_t *compiler, const char *code){
    #define CMP_TOKEN(token, len, s) ((token).code_len == (len) && strncmp((token).code, (s), (len)) == 0)
    #define CMP_TOKEN_PREFIX(token, len, s) ((token).code_len > (len) && strncmp((token).code, (s), (len)) == 0)
    #define ADD_ACTION_CORE(action, force_push_action_slice) { \
        RET_IF_LTZ(functious_compiler_push_action(compiler, (action), (force_push_action_slice))); \
        compiler->local_stack->size += get_action_stack_effect((action)); \
    }
    #define ADD_ACTION(action) ADD_ACTION_CORE(action, false)
    #define ADD_ACTION_FORCE_PUSH_ACTION_SLICE(action) ADD_ACTION_CORE(action, true)
    #define ADD_ACTION_LITERAL(value) { \
        if((value) == NULL)return -1; \
        ADD_ACTION(ACTION_LITERAL); \
        GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_LITERAL), struct value_t *) = value; \
    }
    #define ADD_SYMACTION(action, node) { \
        if((node) == NULL)return -1; \
        ADD_ACTION(action); \
        GET_ACTION_DATA(compiler->current_action - get_action_size((action)), struct sym_t *) = &(node)->sym; \
    }
    #define ADD_VARACTION(action, var_i) { \
        ADD_ACTION(action); \
        GET_ACTION_DATA(compiler->current_action - get_action_size((action)), int) = (var_i); \
    }
    #define LOCAL_STACK_ERROR(sym, msg) { \
        printf("ERROR: " msg " at '" sym "' while parsing local stack:\n"); \
        prettyprint_local_stack(compiler->local_stack); \
        return -1; \
    }

    int show_token = 1;
    int show_var_env = 1;
    int show_upval_env = 1;
    int show_local_stack = 1;
    int show_code_stack = 1;
    int show_action_blocks = 0;
    int show_action_slices = 0;
    int show_nametable = 0;

    struct token_t token;
    functious_compiler_load_code(compiler, code);
    do{
        token = functious_compiler_get_token(compiler);

        if(token.code_len == 0){
            // End of code reached. We'll fall through the bottom of the loop.
        }else if(token.code[0] == '%'){
            char action = get_action_from_code(token.code, token.code_len);
            if(action == ACTION_NONE){
                printf("ERROR: Couldn't get action from token \"%.*s\"\n", token.code_len, token.code);
                return -1;
            }
            ADD_ACTION(action);
        }else if(CMP_TOKEN(token, 1, "@")){
            ADD_ACTION(ACTION_APPLY);
        }else if(CMP_TOKEN(token, 1, "-")){
            ADD_ACTION(ACTION_DROP);
        }else if(CMP_TOKEN(token, 1, "+")){
            ADD_ACTION(ACTION_DUP);
        }else if(CMP_TOKEN(token, 1, "/")){
            ADD_ACTION(ACTION_SWAP);
        }else if(CMP_TOKEN(token, 1, "$")){
            ADD_ACTION(ACTION_MKOBJ);
        }else if(CMP_TOKEN(token, 1, "'")){
            int list_size = compiler->local_stack->size;
            ADD_ACTION(ACTION_MKLIST);
            GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_MKLIST), int) = list_size;
            compiler->local_stack->size = 1;
        }else if(CMP_TOKEN(token, 1, "?")){
            ADD_ACTION(ACTION_MATCH);
        }else if(CMP_TOKEN(token, 1, "<")){
            ADD_ACTION(ACTION_PUSH);
        }else if(CMP_TOKEN(token, 1, ">")){
            ADD_ACTION(ACTION_POP);
        }else if(CMP_TOKEN(token, 1, ".")){
            ADD_ACTION(ACTION_PROP);
        }else if(CMP_TOKEN(token, 2, "..")){
            ADD_ACTION(ACTION_METH);
        }else if(CMP_TOKEN(token, 1, "(")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_PAREN, compiler->local_stack);
            if(new_local_stack == NULL)return -1;

            compiler->local_stack = new_local_stack;
        }else if(CMP_TOKEN(token, 1, ")")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_PAREN){LOCAL_STACK_ERROR(")", "Wrong closing symbol");}
            else if(compiler->local_stack->size != 1){LOCAL_STACK_ERROR(")", "Stack size != 1");}

            compiler->local_stack = pop_local_stack(compiler->local_stack);
            compiler->local_stack->size++;
        }else if(CMP_TOKEN(token, 1, "{")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_BRACE, compiler->local_stack);
            if(new_local_stack == NULL)return -1;

            compiler->local_stack = new_local_stack;
        }else if(CMP_TOKEN(token, 1, "}")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_BRACE){LOCAL_STACK_ERROR("}", "Wrong closing symbol");}
            else if(compiler->local_stack->size != 0){LOCAL_STACK_ERROR("}", "Stack size != 0");}

            compiler->local_stack = pop_local_stack(compiler->local_stack);
        }else if(CMP_TOKEN(token, 1, "|")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_BRACKET){LOCAL_STACK_ERROR("|", "Wrong closing symbol");}
            else if(compiler->local_stack->size != 0){LOCAL_STACK_ERROR("|", "Stack size != 0");}

            compiler->local_stack = pop_local_stack(compiler->local_stack);
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_BRACKET, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            compiler->local_stack = new_local_stack;
        }else if(CMP_TOKEN(token, 1, "[")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_BRACKET, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            struct code_stack_node_t *new_code_stack = make_code_stack_node(compiler->code_stack);
            if(new_code_stack == NULL)return -1;
            struct env_node_t *new_var_env = make_env_node(compiler->var_env);
            if(new_var_env == NULL)return -1;
            struct env_node_t *new_upval_env = make_env_node(compiler->upval_env);
            if(new_upval_env == NULL)return -1;

            compiler->local_stack = new_local_stack;
            compiler->code_stack = new_code_stack;
            compiler->var_env = new_var_env;
            compiler->upval_env = new_upval_env;
        }else if(CMP_TOKEN(token, 1, "]")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_BRACKET){LOCAL_STACK_ERROR("]", "Wrong closing symbol");}
            else if(compiler->local_stack->size != 0){LOCAL_STACK_ERROR("]", "Stack size != 0");}

            int n_vars = env_len(compiler->var_env);
            int n_upvals = env_len(compiler->upval_env);

            struct env_node_t *parent_var_env = compiler->var_env->next;
            struct env_node_t *parent_upval_env = compiler->upval_env->next;
            int n_var_upvals = env_len(parent_var_env);

            struct lambda_template_t *template = make_lambda_template(compiler->code_stack->action_slices, n_var_upvals, n_upvals, n_vars, compiler->lambda_templates);
            if(template == NULL)return -1;
            compiler->lambda_templates = template;

            if(n_upvals > 0){

                // TODO: These checks and their error messages need to be improved. A lot.
                if(parent_var_env == NULL){printf("ERROR: compiler->var_env->next == NULL\n"); return -1;}
                if(parent_upval_env == NULL){printf("ERROR: compiler->upval_env->next == NULL\n"); return -1;}

                int n_parent_vars = env_len(parent_var_env);
                struct env_frame_node_t *frame_node = compiler->upval_env->frame_nodes;
                int upval_i = 0;
                while(frame_node != NULL){
                    const struct sym_t *sym = frame_node->sym;
                    int var_i;
                    if(var_i = env_find(parent_var_env, sym), var_i >= 0){
                        //printf("FOUND PARENT VAR: #%i %s\n", var_i, sym->name);
                        template->upvals[upval_i] = var_i;
                    }else if(var_i = env_add(parent_upval_env, sym), var_i >= 0){
                        //printf("FOUND PARENT UPVAL: #%i %s\n", var_i, sym->name);
                        template->upvals[upval_i] = n_parent_vars + var_i;
                    }else{
                        printf("ERROR: Could not find or add: ");
                        print_sym(sym);
                        printf("\n");
                        return -1;
                    }

                    frame_node = frame_node->next;
                    upval_i++;
                }
            }

            compiler->local_stack = pop_local_stack(compiler->local_stack);
            compiler->code_stack = pop_code_stack(compiler->code_stack);
            compiler->var_env = pop_env_node(compiler->var_env);
            compiler->upval_env = pop_env_node(compiler->upval_env);

            ADD_ACTION_FORCE_PUSH_ACTION_SLICE(ACTION_MKLAMBDA);
            size_t new_action_size = get_action_size(ACTION_MKLAMBDA);
            char *new_action = compiler->current_action - new_action_size;
            GET_ACTION_DATA(new_action, struct lambda_template_t *) = template;
            //RET_IF_LTZ(code_stack_push_action_slice(compiler->code_stack, new_action, new_action_size));
        }else{
            char action;
            int prefix_len;
            if(get_symaction_from_code(token.code, token.code_len, &action, &prefix_len) == 0){
                if(token.code_len == prefix_len){printf("ERROR: action \"%.*s\" requires symbol name\n", token.code_len, token.code); return -1;}
                struct nametable_node_t *node = nametable_get(compiler->nametable, token.code + prefix_len, token.code_len - prefix_len);
                if(action == ACTION_SETVAR){
                    if(node == NULL)return -1;
                    int var_i = env_add(compiler->var_env, &node->sym);
                    //printf("SET VAR: #%i %.*s\n", var_i, token.code_len - prefix_len, token.code + prefix_len);
                    ADD_VARACTION(action, var_i);
                }else{
                    ADD_SYMACTION(action, node);
                }
            }else if(token.code_len >= 2 && token.code[0] == '-' && isdigit(token.code[1])){
                // Add a function (or #define) to verify that all following chars are digits.
                // stick this in parse_int and have it return byref, actual return value is error.
                int i = -parse_int(token.code+1, token.code_len-1);
                struct value_t *value = make_value_int(i);
                ADD_ACTION_LITERAL(value);
            }else if(isdigit(token.code[0])){
                int i = parse_int(token.code, token.code_len);
                struct value_t *value = make_value_int(i);
                ADD_ACTION_LITERAL(value);
            }else if(token.code[0] == '"'){
                char *s = parse_str(token.code+1, token.code_len-2);
                struct value_t *value = make_value_str(s);
                ADD_ACTION_LITERAL(value);
            }else if(token.code[0] == '#'){
                char *s = parse_str(token.code, token.code_len);
                ADD_ACTION(ACTION_COMMENT);
                GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_COMMENT), char *) = s;
            }else if(token.code[0] == '`'){
                struct nametable_node_t *node = nametable_get(compiler->nametable, token.code+1, token.code_len-1);
                if(node == NULL)return -1;
                struct value_t *value = make_value_sym(node->sym.sym_i, node->sym.name);
                ADD_ACTION_LITERAL(value);
            }else{
                struct nametable_node_t *node = nametable_get(compiler->nametable, token.code, token.code_len);
                if(node == NULL)return -1;
                int var_i;
                if(var_i = env_find(compiler->var_env, &node->sym), var_i >= 0){
                    //printf("FOUND VAR: #%i %.*s\n", var_i, token.code_len, token.code);
                    ADD_VARACTION(ACTION_GETVAR, var_i);
                }else if(compiler->local_stack->type == LOCAL_STACK_TYPE_GLOBAL){
                    printf("ERROR: Could not find global: ");
                    print_sym(&node->sym);
                    printf("\n");
                    return -1;
                }else if(var_i = env_add(compiler->upval_env, &node->sym), var_i >= 0){
                    //printf("FOUND UPVAL: #%i %.*s\n", var_i, token.code_len, token.code);
                    ADD_VARACTION(ACTION_GETUPVAL, var_i);
                }else{
                    printf("ERROR: Could not find or add: ");
                    print_sym(&node->sym);
                    printf("\n");
                    return -1;
                }
            }
        }

        if(compiler->debug){
            char c;
            printf(
                "'q'uit, 't'oken(%i), 'n'ametable(%i), 'u'pvals(%i), 'v'ars(%i), 'l'ocal tack(%i), "
                "'c'ode stack(%i), action 'b'locks(%i), action 's'lices(%i), "
                "'d'ebug(%i), 'V'erbosity(%i): ",
                show_token, show_nametable, show_upval_env, show_var_env, show_local_stack,
                show_code_stack, show_action_blocks, show_action_slices,
                compiler->debug, compiler->verbosity
            );
            while(c = getchar(), c != '\n'){
                if(c == 'q')return -1;
                else if(c == 't')show_token ^= 1;
                else if(c == 'n')show_nametable ^= 1;
                else if(c == 'u')show_upval_env ^= 1;
                else if(c == 'v')show_var_env ^= 1;
                else if(c == 'l')show_local_stack ^= 1;
                else if(c == 'c')show_code_stack ^= 1;
                else if(c == 'b')show_action_blocks ^= 1;
                else if(c == 's')show_action_slices = (show_action_slices + 1) % 3;
                else if(c == 'd')compiler->debug ^= 1;
                else if(c == 'V')compiler->verbosity = (compiler->verbosity + 1) % 3;
            }
            printf("\n");
            if(show_token)printf("ROW %i: GOT TOKEN: <%.*s>\n", compiler->code_row_i+1, token.code_len, token.code);
            if(show_nametable)prettyprint_nametable(compiler->nametable);
            if(show_upval_env){printf("Upvals "); prettyprint_env_node(compiler->upval_env);}
            if(show_var_env){printf("Vars "); prettyprint_env_node(compiler->var_env);}
            if(show_local_stack)prettyprint_local_stack(compiler->local_stack);
            if(show_code_stack)prettyprint_code_stack(compiler->code_stack);
            if(show_action_blocks){
                printf("\n");
                prettyprint_action_blocks(compiler->action_blocks);
            }
            if(show_action_slices > 0){
                printf("\n");
                if(show_action_slices == 1){
                    prettyprint_action_slices(compiler->code_stack->action_slices);
                }else if(show_action_slices == 2){
                    struct code_stack_node_t *code_stack = compiler->code_stack;
                    while(code_stack != NULL){
                        prettyprint_action_slices(code_stack->action_slices);
                        code_stack = code_stack->next;
                    }
                }
            }
            if(show_token)printf("ROW %i: GOT TOKEN: <%.*s>\n", compiler->code_row_i+1, token.code_len, token.code);
            printf("\n");
        }
    }while(token.code_len > 0);
    if(compiler->verbosity >= 1)prettyprint_action_slices(compiler->code_stack->action_slices);
    if(compiler->verbosity >= 2)prettyprint_action_blocks(compiler->action_blocks);
    return 0;
}
