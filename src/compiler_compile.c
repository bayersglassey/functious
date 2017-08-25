
#include "includes.h"
#include "util/util.h"
#include "util/string_utils.h"


int functious_compiler_compile(struct functious_compiler_t *compiler, const char *code, const char *fname){
    #define CMP_TOKEN(token, len, s) ((token).code_len == (len) && strncmp((token).code, (s), (len)) == 0)
    #define CMP_TOKEN_PREFIX(token, len, s) ((token).code_len > (len) && strncmp((token).code, (s), (len)) == 0)
    #define ADD_ACTION_CORE(action, force_push_action_slice) { \
        RET_IF_NZ(functious_compiler_push_action(compiler, (action), (force_push_action_slice))); \
        local_stack_add_size(compiler->local_stack, get_action_stack_effect((action))); \
    }
    #define ADD_ACTION(action) ADD_ACTION_CORE(action, false)
    #define ADD_ACTION_FORCE_PUSH_ACTION_SLICE(action) ADD_ACTION_CORE(action, true)
    #define ADD_ACTION_LITERAL(value) { \
        if((value) == NULL)return -1; \
        ADD_ACTION(ACTION_LITERAL); \
        GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_LITERAL), char *) = value; \
    }
    #define ADD_SYMACTION(action, node) { \
        if((node) == NULL)return -1; \
        ADD_ACTION(action); \
        GET_ACTION_DATA(compiler->current_action - get_action_size((action)), struct name_entry_t *) = &(node)->name; \
    }
    #define ADD_ACTION_SRCINFO() { \
        const int action = ACTION_SRCINFO; \
        ADD_ACTION(action); \
        int *data = &GET_ACTION_DATA(compiler->current_action - get_action_size((action)), int); \
        data[0] = compiler->code_row_i; \
    }
    #define ADD_VARACTION(action, var_i) { \
        ADD_ACTION(action); \
        GET_ACTION_DATA(compiler->current_action - get_action_size((action)), int) = (var_i); \
    }
    #define LOCAL_STACK_ERROR(sym, msg, ret) { \
        PRINT_COMPILER_ROW(stderr); \
        fprintf(stderr, "ERROR: " msg " at '" sym "' while parsing local stack:\n"); \
        prettyprint_local_stack(stderr, compiler->local_stack); \
        return ret; \
    }
    #define PRINT_COMPILER_ROW(file) fprintf(file, "FILE \"%s\": ROW %i: ", string_or_NULL(fname), compiler->code_row_i+1);


    // debug options:
    int show_token = 1;
    int show_var_env = 1;
    int show_upval_env = 1;
    int show_local_stack = 1;
    int show_code_stack = 1;
    int show_action_blocks = 0;
    int show_action_slices = 0;
    int show_nametable = 0;

    functious_compiler_load_code(compiler, code);

    while(1){
        struct token_t token = functious_compiler_get_token(compiler);

        if(token.code_len == 0){
            // End of code reached.
            break;
        }

        // BUILTINS
        {
            // "@" "==" "$" etc
            // "%true" "%print" "%is_int" etc
            char action = get_action_from_code(token.code, token.code_len);
            if(action != ACTION_NONE){
                ADD_ACTION(action);
                goto show_debug;
            }
        }

        // SHORTCUTS
        if(CMP_TOKEN(token, 2, "->")){
            ADD_ACTION(ACTION_DROP);
            goto show_debug;
        }

        // IMPORTS
        if(token.code[0] == '~'){
            char *filename = strndup(token.code+1, token.code_len-1);
            struct import_stack_node_t *node = import_stack_add(filename, compiler->import_stack);
            if(node == NULL){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Could not allocate memory for import stack\n"); return -1;}
            compiler->import_stack = node;

            ADD_ACTION(ACTION_IMPORT);
            GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_IMPORT), struct import_stack_node_t *) = node;

            goto show_debug;
        }

        // THENELSE
        if(CMP_TOKEN(token, 1, "?")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_THEN, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            struct code_stack_node_t *new_code_stack = make_code_stack_node(compiler->code_stack);
            if(new_code_stack == NULL)return -1;

            local_stack_add_size(compiler->local_stack, -1);

            compiler->local_stack = new_local_stack;
            compiler->code_stack = new_code_stack;

            ADD_ACTION_SRCINFO();

            goto show_debug;
        }else if(CMP_TOKEN(token, 1, ":")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_THEN){LOCAL_STACK_ERROR("ELSE", "Wrong closing token", COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN);}

            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_ELSE, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            struct code_stack_node_t *new_code_stack = make_code_stack_node(compiler->code_stack);
            if(new_code_stack == NULL)return -1;

            compiler->local_stack = new_local_stack;
            compiler->code_stack = new_code_stack;

            ADD_ACTION_SRCINFO();

            goto show_debug;
        }else if(CMP_TOKEN(token, 1, ";")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_ELSE){LOCAL_STACK_ERROR("ENDIF", "Wrong closing token", COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN);}

            struct local_stack_node_t *then_local_stack = compiler->local_stack->next;
            struct local_stack_node_t *else_local_stack = compiler->local_stack;

            if(then_local_stack->size != else_local_stack->size){
                PRINT_COMPILER_ROW(stderr);
                fprintf(stderr, "ERROR: Stack sizes don't match: then=%i else=%i\n", then_local_stack->size, else_local_stack->size);
                return COMPILER_EXIT_CODE_STACK_SIZES_DONT_MATCH;
            }

            int thenelse_size = then_local_stack->size;
            int thenelse_min_size = INT_MIN(then_local_stack->min_size, else_local_stack->min_size);
            int thenelse_max_size = INT_MAX(then_local_stack->max_size, else_local_stack->max_size);
            compiler->local_stack = pop_local_stack(compiler->local_stack);
            compiler->local_stack = pop_local_stack(compiler->local_stack);


            struct action_slice_t *then_action_slices = compiler->code_stack->next->action_slices;
            struct action_slice_t *else_action_slices = compiler->code_stack->action_slices;
            compiler->code_stack = pop_code_stack(compiler->code_stack);
            compiler->code_stack = pop_code_stack(compiler->code_stack);

            compiler->local_stack->min_size = INT_MIN(compiler->local_stack->min_size, compiler->local_stack->size + thenelse_min_size);
            compiler->local_stack->max_size = INT_MAX(compiler->local_stack->max_size, compiler->local_stack->size + thenelse_max_size);
            compiler->local_stack->size += thenelse_size;

            ADD_ACTION_FORCE_PUSH_ACTION_SLICE(ACTION_THENELSE);
            struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_THENELSE), struct action_slice_t *);
            thenelse_action_slices[0] = then_action_slices;
            thenelse_action_slices[1] = else_action_slices;

            ADD_ACTION_SRCINFO();

            goto show_debug;
        }

        #define ARR_ACTION_OPEN(local_stack_type) { \
            struct local_stack_node_t *new_local_stack = make_local_stack_node(local_stack_type, compiler->local_stack); \
            if(new_local_stack == NULL)return -1; \
            struct code_stack_node_t *new_code_stack = make_code_stack_node(compiler->code_stack); \
            if(new_code_stack == NULL)return -1; \
            \
            compiler->local_stack = new_local_stack; \
            compiler->code_stack = new_code_stack; \
            \
            ADD_ACTION_SRCINFO(); \
        }

        #define ARR_ACTION_CLOSE(arr_action) { \
            int min_size = compiler->local_stack->min_size; \
            int max_size = compiler->local_stack->max_size; \
            int size = compiler->local_stack->size; \
            struct action_slice_t *action_slices = compiler->code_stack->action_slices; \
            \
            compiler->local_stack = pop_local_stack(compiler->local_stack); \
            compiler->code_stack = pop_code_stack(compiler->code_stack); \
            local_stack_add_size(compiler->local_stack, 1); \
            \
            ADD_ACTION_FORCE_PUSH_ACTION_SLICE(arr_action); \
            struct arr_action_data_t *data = &GET_ACTION_DATA(compiler->current_action - get_action_size(arr_action), struct arr_action_data_t); \
            init_arr_action_data(data, min_size, size, max_size, action_slices); \
            \
            ADD_ACTION_SRCINFO(); \
        }

        // PARENS
        if(CMP_TOKEN(token, 1, "(")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_PAREN, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            compiler->local_stack = new_local_stack;
            ADD_ACTION_SRCINFO();
            goto show_debug;
        }else if(CMP_TOKEN(token, 2, "'(")){
            ARR_ACTION_OPEN(LOCAL_STACK_TYPE_EMKARR);
            goto show_debug;
        }else if(CMP_TOKEN(token, 3, "<<(")){
            ARR_ACTION_OPEN(LOCAL_STACK_TYPE_FEARR);
            goto show_debug;
        }else if(CMP_TOKEN(token, 3, ">>(")){
            ARR_ACTION_OPEN(LOCAL_STACK_TYPE_BEARR);
            goto show_debug;
        }else if(CMP_TOKEN(token, 1, ")")){
            if(compiler->local_stack->type == LOCAL_STACK_TYPE_PAREN){
                if(compiler->local_stack->size != 1){LOCAL_STACK_ERROR(")", "Stack size != 1", COMPILER_EXIT_CODE_STACK_SIZE_NOT_ONE);}
                compiler->local_stack = pop_local_stack(compiler->local_stack);
                local_stack_add_size(compiler->local_stack, 1);
                ADD_ACTION_SRCINFO();
                goto show_debug;
            }else if(compiler->local_stack->type == LOCAL_STACK_TYPE_EMKARR){
                ARR_ACTION_CLOSE(ACTION_EMKARR);
                goto show_debug;
            }else if(compiler->local_stack->type == LOCAL_STACK_TYPE_FEARR){
                ARR_ACTION_CLOSE(ACTION_FEARR);
                goto show_debug;
            }else if(compiler->local_stack->type == LOCAL_STACK_TYPE_BEARR){
                ARR_ACTION_CLOSE(ACTION_BEARR);
                goto show_debug;
            }else{LOCAL_STACK_ERROR(")", "Wrong closing token", COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN);}
        }

        // BRACES
        if(CMP_TOKEN(token, 1, "{")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_BRACE, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            // struct env_node_t *new_var_env = make_env_node(compiler->var_env);
            // if(new_var_env == NULL)return -1;
            compiler->local_stack = new_local_stack;
            // compiler->var_env = new_var_env;
            ADD_ACTION_SRCINFO();
            goto show_debug;
        }else if(CMP_TOKEN(token, 1, "}")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_BRACE){LOCAL_STACK_ERROR("}", "Wrong closing token", COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN);}
            compiler->local_stack = pop_local_stack(compiler->local_stack);
            // compiler->var_env = pop_env_node(compiler->var_env);
            ADD_ACTION_SRCINFO();
            goto show_debug;
        }

        // BRACKETS
        if(CMP_TOKEN(token, 1, "[")){
            struct local_stack_node_t *new_local_stack = make_local_stack_node(LOCAL_STACK_TYPE_BRACKET, compiler->local_stack);
            if(new_local_stack == NULL)return -1;
            struct code_stack_node_t *new_code_stack = make_code_stack_node(compiler->code_stack);
            if(new_code_stack == NULL)return -1;
            struct env_node_t *new_var_env = make_env_node(compiler->var_env);
            if(new_var_env == NULL)return -1;
            struct env_node_t *new_upval_env = make_env_node(compiler->upval_env);
            if(new_upval_env == NULL)return -1;

            new_local_stack->size = new_local_stack->min_size = new_local_stack->max_size = 1;
            compiler->local_stack = new_local_stack;
            compiler->code_stack = new_code_stack;
            compiler->var_env = new_var_env;
            compiler->upval_env = new_upval_env;

            ADD_ACTION_SRCINFO();

            goto show_debug;
        }else if(CMP_TOKEN(token, 1, "]")){
            if(compiler->local_stack->type != LOCAL_STACK_TYPE_BRACKET){LOCAL_STACK_ERROR("]", "Wrong closing token", COMPILER_EXIT_CODE_WRONG_CLOSING_TOKEN);}
            else if(compiler->local_stack->size != 1){LOCAL_STACK_ERROR("]", "Stack size != 1", COMPILER_EXIT_CODE_STACK_SIZE_NOT_ONE);}

            int n_vars = env_len(compiler->var_env);
            int n_upvals = env_len(compiler->upval_env);

            struct env_node_t *parent_var_env = compiler->var_env->next;
            struct env_node_t *parent_upval_env = compiler->upval_env->next;
            int n_var_upvals = env_len(parent_var_env);

            struct lambda_template_t *template = make_lambda_template(
                compiler->code_stack->action_slices,
                n_var_upvals, n_upvals, n_vars,
                compiler->lambda_templates
            );
            if(template == NULL)return -1;
            compiler->lambda_templates = template;

            if(n_vars > 0){
                struct env_frame_node_t *frame_node = compiler->var_env->frame_nodes;
                int i = 0;
                while(frame_node != NULL){
                    const struct name_entry_t *name = frame_node->name;
                    template->var_names[i] = name;
                    frame_node = frame_node->next;
                    i++;
                }
            }

            if(n_upvals > 0){

                // TODO: These checks and their error messages need to be improved. A lot.
                if(parent_var_env == NULL){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: compiler->var_env->next == NULL\n"); return -1;}
                if(parent_upval_env == NULL){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: compiler->upval_env->next == NULL\n"); return -1;}

                int n_parent_vars = env_len(parent_var_env);
                struct env_frame_node_t *frame_node = compiler->upval_env->frame_nodes;
                int i = 0;
                while(frame_node != NULL){
                    const struct name_entry_t *name = frame_node->name;
                    int var_i;
                    if(var_i = env_find(parent_var_env, name), var_i >= 0){
                        //printf("FOUND PARENT VAR: #%i %s\n", var_i, name->name);
                        template->upval_is[i] = var_i;
                        template->upval_names[i] = name;
                    }else if(compiler->local_stack->next->type == LOCAL_STACK_TYPE_GLOBAL){
                        PRINT_COMPILER_ROW(stderr);
                        fprintf(stderr, "ERROR: Could not find variable: ");
                        print_name_entry(stderr, name);
                        fprintf(stderr, "\n");
                        return COMPILER_EXIT_CODE_COULDNT_FIND_VARIABLE;
                    }else if(var_i = env_add(parent_upval_env, name), var_i >= 0){
                        //printf("FOUND PARENT UPVAL: #%i %s\n", var_i, name->name);
                        template->upval_is[i] = n_parent_vars + var_i;
                        template->upval_names[i] = name;
                    }else{
                        // Probably only possible to get here via memory error.
                        PRINT_COMPILER_ROW(stderr);
                        fprintf(stderr, "ERROR: Could not find or add: ");
                        print_name_entry(stderr, name);
                        fprintf(stderr, "\n");
                        return -1;
                    }

                    frame_node = frame_node->next;
                    i++;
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
            //RET_IF_NZ(code_stack_push_action_slice(compiler->code_stack, new_action, new_action_size));

            ADD_ACTION_SRCINFO();

            goto show_debug;
        }

        // SYMACTIONS
        {
            char action;
            int prefix_len;
            if(get_nameaction_from_code(token.code, token.code_len, &action, &prefix_len) == 0){
                if(check_name(token.code+prefix_len, token.code_len-prefix_len) < 0){
                    PRINT_COMPILER_ROW(stderr);
                    fprintf(stderr, "ERROR: Malformed symbol: %.*s\n", token.code_len, token.code);
                    return COMPILER_EXIT_CODE_MALFORMED_SYM;
                }
                struct nametable_node_t *node = nametable_get(compiler->nametable, token.code + prefix_len, token.code_len - prefix_len);
                ADD_SYMACTION(action, node);
                goto show_debug;
            }
        }

        // OTHER
        if(token.code[0] == '='){
            if(check_name(token.code+1, token.code_len-1) < 0){
                PRINT_COMPILER_ROW(stderr);
                fprintf(stderr, "ERROR: Malformed name: %.*s\n", token.code_len, token.code);
                return COMPILER_EXIT_CODE_MALFORMED_NAME;
            }
            struct nametable_node_t *node = nametable_get(compiler->nametable, token.code+1, token.code_len-1);
            if(node == NULL)return -1;
            int var_i = env_add(compiler->var_env, &node->name);
            //printf("SET VAR: #%i %.*s\n", var_i, token.code_len - prefix_len, token.code + prefix_len);
            ADD_VARACTION(ACTION_SETVAR, var_i);
        }else if(token.code[0] == '-'){
            // Add a function (or #define) to verify that all following chars are digits.
            // stick this in parse_int and have it return byref, actual return value is error.
            int e=0;
            int i = -parse_int(token.code+1, token.code_len-1, &e);
            if(e<0){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Malformed integer literal: %.*s\n", token.code_len, token.code); return COMPILER_EXIT_CODE_MALFORMED_INT;}
            char *value = make_value_int(i);
            ADD_ACTION_LITERAL(value);
        }else if(isdigit(token.code[0])){
            int e=0;
            int i = parse_int(token.code, token.code_len, &e);
            if(e<0){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Malformed integer literal: %.*s\n", token.code_len, token.code); return COMPILER_EXIT_CODE_MALFORMED_INT;}
            char *value = make_value_int(i);
            ADD_ACTION_LITERAL(value);
        }else if(token.code[0] == '"'){
            if(token.code_len < 2 || token.code[token.code_len-1] != '"'){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Malformed string\n"); return COMPILER_EXIT_CODE_MALFORMED_STR;}
            char *s = parse_str(token.code+1, token.code_len-2);
            char *value = make_value_str(s);
            ADD_ACTION_LITERAL(value);
        }else if(token.code[0] == '#'){
            char *s = parse_str(token.code, token.code_len);
            ADD_ACTION(ACTION_COMMENT);
            GET_ACTION_DATA(compiler->current_action - get_action_size(ACTION_COMMENT), const char *) = s;
        }else if(token.code[0] == '`'){
            if(check_name(token.code+1, token.code_len-1) < 0){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Malformed symbol: %.*s\n", token.code_len, token.code); return COMPILER_EXIT_CODE_MALFORMED_SYM;}
            struct nametable_node_t *node = nametable_get(compiler->nametable, token.code+1, token.code_len-1);
            if(node == NULL)return -1;
            char *value = make_value_sym(&node->name);
            ADD_ACTION_LITERAL(value);
        }else{
            if(check_name(token.code, token.code_len) < 0){PRINT_COMPILER_ROW(stderr); fprintf(stderr, "ERROR: Malformed name: %.*s\n", token.code_len, token.code); return COMPILER_EXIT_CODE_MALFORMED_NAME;}
            struct nametable_node_t *node = nametable_get(compiler->nametable, token.code, token.code_len);
            if(node == NULL)return -1;
            int var_i;
            if(var_i = env_find(compiler->var_env, &node->name), var_i >= 0){
                //printf("FOUND VAR: #%i %.*s\n", var_i, token.code_len, token.code);
                ADD_VARACTION(ACTION_GETVAR, var_i);
            }else if(compiler->local_stack->type == LOCAL_STACK_TYPE_GLOBAL){
                PRINT_COMPILER_ROW(stderr);
                fprintf(stderr, "ERROR: Could not find variable: ");
                print_name_entry(stderr, &node->name);
                fprintf(stderr, "\n");
                return COMPILER_EXIT_CODE_COULDNT_FIND_VARIABLE;
            }else if(var_i = env_add(compiler->upval_env, &node->name), var_i >= 0){
                //printf("FOUND UPVAL: #%i %.*s\n", var_i, token.code_len, token.code);
                ADD_VARACTION(ACTION_GETUPVAL, var_i);
            }else{
                // Probably only possible to get here via memory error.
                PRINT_COMPILER_ROW(stderr);
                fprintf(stderr, "ERROR: Could not find or add: ");
                print_name_entry(stderr, &node->name);
                fprintf(stderr, "\n");
                return -1;
            }
        }

show_debug:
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
            if(show_token){PRINT_COMPILER_ROW(stdout); printf("GOT TOKEN: <%.*s>\n", token.code_len, token.code);}
            if(show_nametable)prettyprint_nametable(compiler->nametable);
            if(show_upval_env){printf("Upvals "); prettyprint_env_node(compiler->upval_env);}
            if(show_var_env){printf("Vars "); prettyprint_env_node(compiler->var_env);}
            if(show_local_stack)prettyprint_local_stack(stdout, compiler->local_stack);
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
    }
    if(compiler->verbosity >= 1)prettyprint_action_slices(compiler->code_stack->action_slices);
    if(compiler->verbosity >= 2)prettyprint_action_blocks(compiler->action_blocks);
    return 0;
}
