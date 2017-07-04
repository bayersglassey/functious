
#include <stdbool.h>
#include "includes.h"
#include "util/util.h"



/*********
 * STACK *
 *********/

#if INTERFACE
    struct runtime_stack_t {
        char *value;
        struct runtime_stack_t *next;
    };

    struct runtime_env_stack_t {
        int n_values;
        char **values;
        const struct name_entry_t **value_names;
        struct runtime_env_stack_t *next;
    };

#   define RUNTIME_STACK_TYPE_GLOBAL    0
#   define RUNTIME_STACK_TYPE_LAMBDA    1
#   define RUNTIME_STACK_TYPE_THENELSE  2
    struct runtime_code_stack_t {
        int type;
        const struct action_slice_t *action_slices;
        const char *action;
        struct runtime_code_stack_t *next;
    };
#endif


struct runtime_stack_t *make_runtime_stack(char *value, struct runtime_stack_t *next){
    struct runtime_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->value = value;
    stack->next = next;
    return stack;
}
struct runtime_env_stack_t *make_runtime_env_stack(int n_values, struct runtime_env_stack_t *next){
    struct runtime_env_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    char **values = malloc(sizeof(*values) * n_values);
    if(values == NULL)return NULL;
    const struct name_entry_t **value_names = malloc(sizeof(*value_names) * n_values);
    if(value_names == NULL)return NULL;
    for(int i=0; i<n_values; i++){
        values[i] = make_value_err();
        value_names[i] = NULL;
        if(values[i] == NULL)goto err;
    }
    stack->values = values;
    stack->value_names = value_names;
    stack->n_values = n_values;
    stack->next = next;
    return stack;
err:
    // free values, stack
    return NULL;
}
struct runtime_code_stack_t *make_runtime_code_stack(int type, const struct action_slice_t *action_slices, struct runtime_code_stack_t *next){
    struct runtime_code_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->type = type;
    stack->action_slices = action_slices;
    stack->action = (action_slices == NULL)? NULL: action_slices->actions;
    stack->next = next;
    return stack;
}

struct runtime_stack_t *pop_runtime_stack(struct runtime_stack_t *stack){
    if(stack == NULL)return NULL;
    struct runtime_stack_t *next = stack->next;
    // free stack
    return next;
}
struct runtime_env_stack_t *pop_runtime_env_stack(struct runtime_env_stack_t *stack){
    if(stack == NULL)return NULL;
    struct runtime_env_stack_t *next = stack->next;
    // free stack
    return next;
}
struct runtime_code_stack_t *pop_runtime_code_stack(struct runtime_code_stack_t *stack){
    if(stack == NULL)return NULL;
    struct runtime_code_stack_t *next = stack->next;
    // free stack
    return next;
}

void prettyprint_runtime_stack(struct runtime_stack_t *stack){
    printf("Stack:\n");
    while(stack != NULL){
        printf("  ");
        print_value(stack->value);
        printf("\n");
        stack = stack->next;
    }
}
void prettyprint_runtime_env_stack(struct runtime_env_stack_t *stack){
    printf("EnvStack:\n");
    while(stack != NULL){
        printf("  Node:\n");
        char **values = stack->values;
        int n_values = stack->n_values;
        for(int i=0; i < n_values; i++){
            printf("    ");
            print_value(values[i]);
            printf("\n");
        }
        stack = stack->next;
    }
}
void prettyprint_runtime_code_stack(struct runtime_code_stack_t *stack){
    printf("CodeStack:\n");
    while(stack != NULL){
        printf("  ");
        print_action(stack->action);
        printf("\n");
        stack = stack->next;
    }
}

void repr_runtime_stack(int depth, struct runtime_stack_t *stack){
    if(stack == NULL)return;
    struct runtime_stack_t *next = stack->next;
    if(next != NULL){
        repr_runtime_stack(depth, next);
        print_separator(depth);
    }
    repr_value(depth, stack->value);
}



/***********
 * RUNTIME *
 ***********/

#if INTERFACE
    struct runtime_t {
        int debug;
        int verbosity;
        const struct nametable_t *nametable;
        struct runtime_code_stack_t *code_stack;
        struct runtime_env_stack_t *var_env;
        struct runtime_env_stack_t *upval_env;
        struct runtime_stack_t *stack;
    };
#endif


//struct runtime_t *make_runtime(const struct nametable_t *nametable, const struct action_slice_t *action_slices){
struct runtime_t *make_runtime(const struct functious_compiler_t *compiler){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)goto err;
    struct runtime_code_stack_t *code_stack = make_runtime_code_stack(RUNTIME_STACK_TYPE_GLOBAL, compiler->code_stack->action_slices, NULL);
    if(code_stack == NULL)goto err;
    struct runtime_env_stack_t *var_env = make_runtime_env_stack(env_len(compiler->var_env), NULL);
    if(var_env == NULL)goto err;
    struct runtime_env_stack_t *upval_env = make_runtime_env_stack(0, NULL);
    if(upval_env == NULL)goto err;

    {
        int i = 0;
        struct env_frame_node_t *frame_node = compiler->var_env->frame_nodes;
        while(frame_node != NULL){
            var_env->value_names[i] = frame_node->name;
            frame_node = frame_node->next;
            i++;
        }
    }

    runtime->debug = 0;
    runtime->verbosity = 0;
    runtime->nametable = compiler->nametable;
    runtime->code_stack = code_stack;
    runtime->var_env = var_env;
    runtime->upval_env = upval_env;
    runtime->stack = NULL;
    return runtime;
err:
    return NULL;
}

int runtime_call_action_slice(struct runtime_t *runtime, int stack_type, struct action_slice_t *action_slice){
    struct runtime_code_stack_t *code_stack = make_runtime_code_stack(stack_type, action_slice, runtime->code_stack);
    if(code_stack == NULL)goto err;
    runtime->code_stack = code_stack;
    return 0;
err:
    return -1;
}
int runtime_call(struct runtime_t *runtime, int stack_type, struct lambda_t *lambda){
    const struct lambda_template_t *template = lambda->template;

    // Check for the identity function, [], since that thing doesn't actually have any code to run
    if(template->action_slices != NULL){
        int n_vars = template->n_vars;
        int n_upvals = template->n_upvals;

        struct runtime_env_stack_t *var_env = make_runtime_env_stack(n_vars, runtime->var_env);
        if(var_env == NULL)goto err;
        struct runtime_env_stack_t *upval_env = make_runtime_env_stack(n_upvals, runtime->upval_env);
        if(upval_env == NULL)goto err;

        for(int i=0; i < n_vars; i++){
            var_env->value_names[i] = template->var_names[i];
        }

        for(int i=0; i < n_upvals; i++){
            char *upval = lambda->upvals[i];
            attach_value(upval);
            upval_env->values[i] = upval;
            upval_env->value_names[i] = template->upval_names[i];
        }

        RET_IF_LTZ(runtime_call_action_slice(runtime, stack_type, template->action_slices));

        runtime->var_env = var_env;
        runtime->upval_env = upval_env;
    }

    return 0;
err:
    return -1;
}

int runtime_run(struct runtime_t *runtime){

    int show_nametable = 0;
    int show_stack = 1;
    int show_code_stack = 0;
    int show_var_env = 1;
    int show_upval_env = 1;

    while(runtime->code_stack != NULL){
        if(runtime->debug){
            char c;
            printf(
                "'q'uit, 'n'ametable(%i), 's'tack(%i), 'c'ode stack(%i), 'v'ar stack(%i), 'u'pval stack(%i), 'd'ebug(%i): ",
                show_nametable, show_stack, show_code_stack, show_var_env, show_upval_env, runtime->debug
            );
            while(c = getchar(), c != '\n'){
                if(c == 'q')return -1;
                else if(c == 'n')show_nametable ^= 1;
                else if(c == 's')show_stack ^= 1;
                else if(c == 'c')show_code_stack ^= 1;
                else if(c == 'v')show_var_env ^= 1;
                else if(c == 'u')show_upval_env ^= 1;
                else if(c == 'd')runtime->debug ^= 1;
                else if(c == 'V')runtime->verbosity = (runtime->verbosity + 1) % 2;
            }
        }
        int debug = runtime->debug;

        if(runtime->verbosity >= 1 || debug){printf("RUNNING ACTION: "); print_action(runtime->code_stack->action); printf("\n");}

        RET_IF_LTZ(runtime_step(runtime));

        if(debug){
            if(show_nametable)prettyprint_nametable(runtime->nametable);
            if(show_stack)prettyprint_runtime_stack(runtime->stack);
            if(show_code_stack)prettyprint_runtime_code_stack(runtime->code_stack);
            if(show_var_env){printf("Vars "); prettyprint_runtime_env_stack(runtime->var_env);}
            if(show_upval_env){printf("Upvals "); prettyprint_runtime_env_stack(runtime->upval_env);}
        }
    }
    return 0;
}

int runtime_inc_action(struct runtime_t *runtime){
    struct runtime_code_stack_t *code_stack = runtime->code_stack;
    const struct action_slice_t *action_slice = code_stack->action_slices;
    const char *action = code_stack->action;
    size_t action_size = get_action_size(*action);
    action += action_size;
    if(action >= action_slice->actions + action_slice->actions_len){
        action_slice = action_slice->next;
        if(action_slice != NULL){
            code_stack->action_slices = action_slice;
            code_stack->action = action_slice->actions;
            return 0;
        }else{
            if(code_stack->type == RUNTIME_STACK_TYPE_LAMBDA){
                runtime->var_env = pop_runtime_env_stack(runtime->var_env);
                runtime->upval_env = pop_runtime_env_stack(runtime->upval_env);
            }

            code_stack = code_stack->next;
            runtime->code_stack = code_stack;
        }
        return 0;
    }else{
        code_stack->action = action;
        return 0;
    }
}

int runtime_step(struct runtime_t *runtime){
    const char *err_msg = "";
    struct runtime_code_stack_t *code_stack = runtime->code_stack;
    if(code_stack == NULL){err_msg = "NULL code_stack"; goto err;}
    const struct action_slice_t *action_slice = code_stack->action_slices;
    if(action_slice == NULL){err_msg = "NULL action_slice"; goto err;}
    const char *action = code_stack->action;
    if(action == NULL){err_msg = "NULL action"; goto err;}
    // size_t action_size = get_action_size(*action);

    #define CASE_ACTION_MKVALUE(value) { \
        if((value) == NULL){err_msg = "Could not allocate memory for value"; goto err;} \
        struct runtime_stack_t *new_stack = make_runtime_stack((value), runtime->stack); \
        if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;} \
        runtime->stack = new_stack; \
    }
    #define CASE_ACTION_PUSH(value) { \
        struct runtime_stack_t *new_stack = make_runtime_stack((value), runtime->stack); \
        if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;} \
        attach_value(value); \
        runtime->stack = new_stack; \
    }
    #define CASE_ACTION_IS(type) { \
        if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;} \
        char *value = runtime->stack->value; \
        char *new_value = make_value_bool(VALUE_IS(value, type)); \
        if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;} \
        detach_value(value); \
        runtime->stack->value = new_value; \
    }
    #define CASE_ACTION_POP2() \
        struct runtime_stack_t *stack0 = runtime->stack; \
        if(stack0 == NULL){err_msg = "NULL stack"; goto err;} \
        struct runtime_stack_t *stack1 = stack0->next; \
        if(stack1 == NULL){err_msg = "single-element stack"; goto err;} \
        char *value0 = stack0->value; \
        char *value1 = stack1->value;

    switch(*action){

        case ACTION_NONE: {
            break;
        } case ACTION_APPLY: {
            runtime_inc_action(runtime);

            CASE_ACTION_POP2();
            if(!(VALUE_IS_LAMBDA(value1))){err_msg = "Not a lambda"; goto err;}

            runtime->stack = pop_runtime_stack(runtime->stack);
            runtime->stack = pop_runtime_stack(runtime->stack);
            runtime->stack = make_runtime_stack(value0, runtime->stack);
            if(runtime->stack == NULL){err_msg = "Could not grow stack"; goto err;}
            RET_IF_LTZ(runtime_call(runtime, RUNTIME_STACK_TYPE_LAMBDA, GET_VALUE_LAMBDA(value1)));

            detach_value(value0);
            goto dont_inc_action;
        } case ACTION_MKLAMBDA: {
            struct lambda_template_t *template = GET_ACTION_DATA(action, struct lambda_template_t *);
            char *value = make_value_lambda(template);
            CASE_ACTION_MKVALUE(value); // careful: modifies runtime->stack

            struct lambda_t *lambda = GET_VALUE_LAMBDA(value);

            int n_upvals = template->n_upvals;
            int n_var_upvals = template->n_var_upvals;
            int *upval_is = template->upval_is;

            for(int i=0; i < n_upvals; i++){
                int upval_i = upval_is[i];
                char *upval = (upval_i < n_var_upvals)?
                    runtime->var_env->values[upval_i]
                :
                    runtime->upval_env->values[upval_i - n_var_upvals]
                ;
                attach_value(upval);
                lambda->upvals[i] = upval;
            }
            break;
        } case ACTION_LITERAL: {
            char *value = GET_ACTION_DATA(action, char *);
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_COMMENT: {
            break;
        }

        case ACTION_ERR: {
            char *value = make_value_err();
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_TRUE: {
            char *value = make_value_bool(1);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_FALSE: {
            char *value = make_value_bool(0);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_NIL: {
            char *value = make_value_nil();
            CASE_ACTION_MKVALUE(value);
            break;
        }

        case ACTION_SETMETH: {
            // The syntax looks like a sort of dual of GETMETH, but I
            // don't think it's actually a meaningful action
            abort();
            break;
        } case ACTION_SETPROP: {
            CASE_ACTION_POP2();
            if(!(VALUE_IS_OBJ(value1))){err_msg = "Not an obj"; goto err;}

            char *new_value = make_value_obj();
            if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;}

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            struct obj_node_t *new_node = obj_node_set(
                GET_VALUE_OBJ(value1)->nodes,
                name,
                value0
            );
            GET_VALUE_OBJ(new_value)->nodes = new_node;

            detach_value(value1);
            stack1->value = new_value;
            runtime->stack = pop_runtime_stack(stack0);
            break;
        } case ACTION_GETMETH: {

            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "NULL stack"; goto err;}
            char *value0 = stack0->value;

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            char *value = obj_node_get(
                GET_VALUE_OBJ(value0)->nodes,
                name
            );

            if(value == NULL){
                value = make_value_err();
                CASE_ACTION_MKVALUE(value);
            }else{
                runtime_inc_action(runtime);

                if(!(VALUE_IS_LAMBDA(value))){err_msg = "Not a lambda"; goto err;}
                runtime->stack->value = value0;
                RET_IF_LTZ(runtime_call(runtime, RUNTIME_STACK_TYPE_LAMBDA, GET_VALUE_LAMBDA(value)));

                goto dont_inc_action;
            }
            break;
        } case ACTION_GETPROP: {
            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "NULL stack"; goto err;}
            char *value0 = stack0->value;

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            char *value = obj_node_get(
                GET_VALUE_OBJ(value0)->nodes,
                name
            );

            if(value == NULL){
                value = make_value_err();
                if(value == NULL){err_msg = "Could not allocate memory for value"; goto err;}
            }else attach_value(value);

            detach_value(value0);
            stack0->value = value;
            break;
        } case ACTION_SETVAR: {
            if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;}
            int offset = GET_ACTION_DATA(action, int);
            char **value_ptr = runtime->var_env->values + offset;
            detach_value(*value_ptr);
            *value_ptr = runtime->stack->value;
            runtime->stack = pop_runtime_stack(runtime->stack);
            break;
        } case ACTION_GETVAR: {
            int offset = GET_ACTION_DATA(action, int);
            char *value = runtime->var_env->values[offset];
            CASE_ACTION_PUSH(value);
            break;
        } case ACTION_GETUPVAL: {
            int offset = GET_ACTION_DATA(action, int);
            char *value = runtime->upval_env->values[offset];
            CASE_ACTION_PUSH(value);
            break;
        } case ACTION_METH: {
            runtime_inc_action(runtime);

            CASE_ACTION_POP2();
            if(!(VALUE_IS_LAMBDA(value0))){err_msg = "Not a lambda"; goto err;}

            runtime->stack = pop_runtime_stack(runtime->stack);
            runtime->stack->value = value1;
            RET_IF_LTZ(runtime_call(runtime, RUNTIME_STACK_TYPE_LAMBDA, GET_VALUE_LAMBDA(value0)));

            detach_value(value1);
            goto dont_inc_action;
        } case ACTION_DUP: {
            if(runtime->stack == NULL){err_msg = "Tried to dup a NULL stack"; goto err;}
            char *value = runtime->stack->value;
            struct runtime_stack_t *new_stack = make_runtime_stack(value, runtime->stack);
            if(new_stack == NULL){err_msg = "Could not grow stack"; goto err;}
            attach_value(value);
            runtime->stack = new_stack;
            break;
        } case ACTION_DROP: {
            if(runtime->stack == NULL){err_msg = "Tried to drop a NULL stack"; goto err;}
            detach_value(runtime->stack->value);
            runtime->stack = pop_runtime_stack(runtime->stack);
            break;
        } case ACTION_SWAP: {
            struct runtime_stack_t *stack0 = runtime->stack;
            if(stack0 == NULL){err_msg = "Tried to swap a NULL stack"; goto err;}
            struct runtime_stack_t *stack1 = stack0->next;
            if(stack1 == NULL){err_msg = "Tried to swap a single-element stack"; goto err;}
            stack0->next = stack1->next;
            stack1->next = stack0;
            runtime->stack = stack1;
            break;
        } case ACTION_THENELSE: {
            if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;}
            char *value = runtime->stack->value;
            if(!(VALUE_IS_BOOL(value))){
                char *new_value = make_value_err();
                if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;}
                detach_value(value);
                runtime->stack->value = new_value;
            }else{
                detach_value(value);
                runtime->stack = pop_runtime_stack(runtime->stack);

                struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
                struct action_slice_t *action_slice = thenelse_action_slices[GET_VALUE_BOOL(value)? 0: 1];

                runtime_inc_action(runtime);
                RET_IF_LTZ(runtime_call_action_slice(runtime, RUNTIME_STACK_TYPE_THENELSE, action_slice));
                goto dont_inc_action;
            }
            break;
        } case ACTION_PRINT: {
            if(runtime->stack == NULL){err_msg = "Tried to print a NULL stack"; goto err;}
            printf("PRINT:\n");
            int depth = get_new_depth(0);
            repr_value(depth, runtime->stack->value);
            printf("\n");
            detach_value(runtime->stack->value);
            runtime->stack = pop_runtime_stack(runtime->stack);
            break;
        } case ACTION_PRINTSTACK: {
            printf("PRINTSTACK:\n");
            int depth = get_new_depth(0);
            repr_runtime_stack(depth, runtime->stack);
            printf("\n");
            break;
        } case ACTION_PRINTVARS: {
            printf("PRINTVARS:\n");
            int depth = get_new_depth(0);
            int depth2 = get_new_depth(depth);
            for(int i = 0; i < runtime->var_env->n_values; i++){
                print_tabs(depth);
                printf("%s:\n", runtime->var_env->value_names[i]->name);
                repr_value(depth2, runtime->var_env->values[i]);
                printf("\n");
            }
            break;
        } case ACTION_PRINTUPVALS: {
            printf("PRINTUPVALS:\n");
            int depth = get_new_depth(0);
            int depth2 = get_new_depth(depth);
            for(int i = 0; i < runtime->upval_env->n_values; i++){
                print_tabs(depth);
                printf("%s:\n", runtime->upval_env->value_names[i]->name);
                repr_value(depth2, runtime->upval_env->values[i]);
                printf("\n");
            }
            break;
        } case ACTION_BREAKPOINT: {
            runtime->debug ^= 1;
            break;
        } case ACTION_ASSERT: {
            // ???
            break;
        } case ACTION_MKOBJ: {
            char *value = make_value_obj();
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_MKLIST: {
            char *new_value = make_value_nil();
            if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;}

            int size = GET_ACTION_DATA(action, int);
            for(int i = 0; i < size; i++){
                struct runtime_stack_t *stack = runtime->stack;
                if(stack == NULL){err_msg = "Not enough values on stack"; goto err;}
                char *value = stack->value;
                new_value = make_value_list(value, new_value);
                if(new_value == NULL){err_msg = "Could not allocate memory for value"; goto err;}
                runtime->stack = pop_runtime_stack(stack);
            }

            CASE_ACTION_PUSH(new_value);
            break;
        } case ACTION_HEAD: {
            break;
        } case ACTION_TAIL: {
            break;
        } case ACTION_PUSH: {
            break;
        } case ACTION_POP: {
            break;
        } case ACTION_EQ: {
            break;
        }

        case ACTION_IS_INT: {
            CASE_ACTION_IS(VALUE_TYPE_INT);
            break;
        } case ACTION_IS_STR: {
            CASE_ACTION_IS(VALUE_TYPE_STR);
            break;
        } case ACTION_IS_SYM: {
            CASE_ACTION_IS(VALUE_TYPE_SYM);
            break;
        } case ACTION_IS_LAMBDA: {
            CASE_ACTION_IS(VALUE_TYPE_LAMBDA);
            break;
        } case ACTION_IS_OBJ: {
            CASE_ACTION_IS(VALUE_TYPE_OBJ);
            break;
        } case ACTION_IS_NIL: {
            CASE_ACTION_IS(VALUE_TYPE_NIL);
            break;
        } case ACTION_IS_LIST: {
            CASE_ACTION_IS(VALUE_TYPE_LIST);
            break;
        } case ACTION_IS_BOOL: {
            CASE_ACTION_IS(VALUE_TYPE_BOOL);
            break;
        } case ACTION_IS_ERR: {
            CASE_ACTION_IS(VALUE_TYPE_ERR);
            break;
        }

        case ACTION_REC: {
            break;
        } case ACTION_FUNCTIOUS: {
            break;
        } case ACTION_VERSION: {
            break;
        } default: {
            err_msg = "Unrecognized action";
            goto err;
        }
    }

    return runtime_inc_action(runtime);

dont_inc_action:
    return 0;
err:
    printf("ERROR: At ");
    print_action(action);
    printf(": %s\n", err_msg);
    return -1;
}

