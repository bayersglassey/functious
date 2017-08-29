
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

    struct runtime_code_stack_t {

        // first action -- also determines the "type" of the code stack:
        // calling_action == NULL ---> global stack
        // *calling_action == ACTION_APPLY ---> lambda stack
        // *calling_action == ACTION_EMKARR ---> emkarr stack
        // ...etc
        const const char *calling_action;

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
struct runtime_code_stack_t *make_runtime_code_stack(const char *calling_action, const struct action_slice_t *action_slices, struct runtime_code_stack_t *next){
    struct runtime_code_stack_t *stack = malloc(sizeof(*stack));
    if(stack == NULL)return NULL;
    stack->calling_action = calling_action;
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
        int code_row_i;
        int debug;
        int verbosity;
        const struct nametable_t *nametable;
        struct runtime_code_stack_t *code_stack;
        struct runtime_env_stack_t *var_env;
        struct runtime_env_stack_t *upval_env;
        struct runtime_stack_t *stack;
    };
#endif


struct runtime_t *make_runtime(const struct nametable_t *nametable, struct action_slice_t *action_slices, struct env_node_t *var_env){
    struct runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)goto err;

    runtime->code_row_i = 0;
    runtime->code_stack = NULL;
    runtime->var_env = NULL;
    runtime->upval_env = NULL;
    runtime->debug = 0;
    runtime->verbosity = 0;
    runtime->nametable = nametable;

    // If we move to having the stack be a C array, move this line to runtime_call_global_action_slice()
    runtime->stack = NULL;

    if(runtime_call_global_action_slice(runtime, action_slices, var_env))goto err;

    return runtime;
err:
    return NULL;
}

int runtime_call_global_action_slice(struct runtime_t *runtime, struct action_slice_t *action_slices, struct env_node_t *var_env0){

    struct runtime_code_stack_t *code_stack = make_runtime_code_stack(NULL, action_slices, runtime->code_stack);
    if(code_stack == NULL)goto err;
    struct runtime_env_stack_t *var_env = make_runtime_env_stack(env_len(var_env0), runtime->var_env);
    if(var_env == NULL)goto err;
    struct runtime_env_stack_t *upval_env = make_runtime_env_stack(0, runtime->upval_env);
    if(upval_env == NULL)goto err;

    if(var_env0 != NULL){
        int i = 0;
        struct env_frame_node_t *frame_node = var_env0->frame_nodes;
        while(frame_node != NULL){
            var_env->value_names[i] = frame_node->name;
            frame_node = frame_node->next;
            i++;
        }
    }

    runtime->code_stack = code_stack;
    runtime->var_env = var_env;
    runtime->upval_env = upval_env;

    return 0;
err:
    return -1;
}
int runtime_call_action_slice(struct runtime_t *runtime, const char *calling_action, struct action_slice_t *action_slice){
    struct runtime_code_stack_t *code_stack = make_runtime_code_stack(calling_action, action_slice, runtime->code_stack);
    if(code_stack == NULL)goto err;
    runtime->code_stack = code_stack;
    return 0;
err:
    return -1;
}
int runtime_call(struct runtime_t *runtime, const char *calling_action, struct lambda_t *lambda){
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

        RET_IF_NZ(runtime_call_action_slice(runtime, calling_action, template->action_slices));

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

        if(runtime->verbosity >= 1 || debug){printf("\nRUNNING ACTION: "); print_action(runtime->code_stack->action); printf("\n");}

        RET_IF_NZ(runtime_step(runtime));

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

        if(action_slice != NULL)code_stack->action = action_slice->actions;
        else code_stack->action = NULL;

        code_stack->action_slices = action_slice;
        return 0;
    }else{
        code_stack->action = action;
        return 0;
    }
}

int runtime_step(struct runtime_t *runtime){
    const char *err_msg = "";
    struct runtime_code_stack_t *code_stack = runtime->code_stack;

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
    #define CASE_ACTION_DROP() \
        runtime->stack = pop_runtime_stack(runtime->stack);
    #define CASE_ACTION_PUSH_ERR() { \
        char *value = make_value_err(); \
        CASE_ACTION_MKVALUE(value); \
    }
    #define CASE_ACTION_IS(type) { \
        CASE_ACTION_POP(value); \
        char *new_value = make_value_bool(VALUE_IS(value, type)); \
        CASE_ACTION_MKVALUE(new_value); \
        detach_value(value); \
    }
    #define CASE_ACTION_GET(value_var) \
        if(runtime->stack == NULL){err_msg = "NULL stack"; goto err;} \
        char *value_var = runtime->stack->value;
    #define CASE_ACTION_POP(value_var) \
        CASE_ACTION_GET(value_var); \
        runtime->stack = pop_runtime_stack(runtime->stack);

    while(1){

        // CALLER CAN NOT DETECT THIS UNTIL THEY RUN US AND WE DO THIS NO-OP,
        // LEAVING RUNTIME->CODE_STACK NULL.
        if(code_stack == NULL)return 0;

        if(code_stack->action_slices == NULL){
            const char *calling_action = code_stack->calling_action;
            if(calling_action == NULL){
                // do nothing. Just makes sure we don't deref the pointer.
            }else if(*calling_action == ACTION_APPLY){
                runtime->var_env = pop_runtime_env_stack(runtime->var_env);
                runtime->upval_env = pop_runtime_env_stack(runtime->upval_env);
            }else if(*calling_action == ACTION_EMKARR){
                struct arr_action_data_t *data = &GET_ACTION_DATA(calling_action, struct arr_action_data_t);

                char *value = make_value_arr(data->size);
                if(value == NULL){err_msg="Could not allocate memory for value"; goto err;}

                struct arr_t *arr = GET_VALUE_ARR(value);
                for(int i = data->size - 1; i >= 0; i--){
                    char *stack_value = runtime->stack->value;
                    arr->values[i] = stack_value;
                    attach_value(stack_value);
                    runtime->stack = pop_runtime_stack(runtime->stack);
                }
                CASE_ACTION_PUSH(value);
            }else if(*calling_action == ACTION_FEARR || *calling_action == ACTION_BEARR){
                struct arr_action_data_t *data = &GET_ACTION_DATA(calling_action, struct arr_action_data_t);

                printf("FEARR OR BEARR! 2\n");
                printf("min: %i, size: %i, max: %i\n", data->min_size, data->size, data->max_size);

                // !!! The following should be packaged up in a function somewhere...
                // get_runtime_stack() or sth...
                struct runtime_stack_t *stack = runtime->stack;
                for(int i = 0; i < data->size; i++)stack = stack->next;

                struct arr_t *arr = GET_VALUE_ARR(stack->value);
                int old_size = arr_len(arr);

                int add_size = data->size;
                if(data->min_size < 0)add_size += data->min_size;

                if(arr_resize(arr, old_size + add_size, false) < 0){err_msg="Could not resize array"; goto err;}
                for(int i = add_size - 1; i >= 0; i--){
                    char *stack_value = runtime->stack->value;
                    arr->values[old_size + i] = stack_value;
                    attach_value(stack_value);
                    runtime->stack = pop_runtime_stack(runtime->stack);
                }
            }

            code_stack = code_stack->next;
            runtime->code_stack = code_stack;
        }else{
            break;
        }
    }

    const char *action = code_stack->action;
    if(action == NULL){err_msg = "NULL action"; goto err;}
    // size_t action_size = get_action_size(*action);

    switch(*action){

        case ACTION_NONE: {
            break;
        } case ACTION_APPLY: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_POP(value1);

            if(!(VALUE_IS_LAMBDA(value1))){CASE_ACTION_PUSH_ERR(); break;}

            runtime_inc_action(runtime);
            CASE_ACTION_PUSH(value0);
            RET_IF_NZ(runtime_call(runtime, action, GET_VALUE_LAMBDA(value1)));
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
        } case ACTION_VOID: {
            char *value = make_value_void();
            CASE_ACTION_MKVALUE(value);
            break;
        }

        case ACTION_SETPROP: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_GET(value1);

            if(VALUE_IS_ERR(value0) || !(VALUE_IS_OBJ(value1))){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            char *new_value = copy_value(value1);
            if(new_value == NULL){err_msg = "Could not allocate memory for copied value"; goto err;}

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            if(obj_set(GET_VALUE_OBJ(new_value), name, value0) < 0){err_msg = "Could not allocate memory for setting value"; goto err;}

            runtime->stack->value = new_value;

            break;
        } case ACTION_GETPROP: {
            CASE_ACTION_GET(value0)

            struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
            char *prop_value = obj_get(
                GET_VALUE_OBJ(value0),
                name
            );

            if(prop_value == NULL){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            detach_value(value0);
            attach_value(prop_value);
            runtime->stack->value = prop_value;
            break;
        // } case ACTION_POPPROP: {
        } case ACTION_SETVAR: {
            CASE_ACTION_POP(value0);
            int offset = GET_ACTION_DATA(action, int);
            char **value_ptr = runtime->var_env->values + offset;
            detach_value(*value_ptr);
            *value_ptr = value0;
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
        } case ACTION_DUP: {
            CASE_ACTION_GET(value0);
            CASE_ACTION_PUSH(value0);
            break;
        } case ACTION_DROP: {
            CASE_ACTION_DROP();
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
        } case ACTION_NIP: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_DROP();
            CASE_ACTION_PUSH(value0);
            break;
        } case ACTION_TUCK: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_POP(value1);
            CASE_ACTION_PUSH(value0);
            CASE_ACTION_PUSH(value1);
            CASE_ACTION_PUSH(value0);
            break;
        } case ACTION_OVER: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_GET(value1);
            CASE_ACTION_PUSH(value0);
            CASE_ACTION_PUSH(value1);
            break;
        }

        case ACTION_THENELSE: {
            CASE_ACTION_POP(value0);
            if(!(VALUE_IS_BOOL(value0))){CASE_ACTION_PUSH_ERR(); break;}

            struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
            struct action_slice_t *action_slice = thenelse_action_slices[GET_VALUE_BOOL(value0)? 0: 1];
            detach_value(value0);

            runtime_inc_action(runtime);
            RET_IF_NZ(runtime_call_action_slice(runtime, action, action_slice));
            goto dont_inc_action;
        } case ACTION_IMPORT: {
            struct import_stack_node_t *node = GET_ACTION_DATA(action, struct import_stack_node_t *);

            runtime_inc_action(runtime);
            RET_IF_NZ(runtime_call_global_action_slice(runtime, node->action_slices, node->var_env));
            goto dont_inc_action;
        } case ACTION_PRINT: {
            CASE_ACTION_POP(value0);
            printf("PRINT:\n");
            int depth = get_new_depth(0);
            repr_value(depth, value0);
            printf("\n");
            detach_value(value0);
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
            CASE_ACTION_POP(value);
            if(!VALUE_IS_TRUE(value)){err_msg = "Failed assertion"; goto err;}
            break;
        } case ACTION_MKOBJ: {
            char *value = make_value_obj(0);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_MKARR: {
            char *value = make_value_arr(0);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_EMKARR: {
            printf("EMKARR!\n");
            struct arr_action_data_t *data = &GET_ACTION_DATA(action, struct arr_action_data_t);

            runtime_inc_action(runtime);
            RET_IF_NZ(runtime_call_action_slice(runtime, action, data->action_slices));
            goto dont_inc_action;
        } case ACTION_FEARR: case ACTION_BEARR: {
            printf("FEARR OR BEARR!\n");
            CASE_ACTION_GET(value0);
            if(!(VALUE_IS_ARR(value0))){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            struct arr_t *arr = GET_VALUE_ARR(value0);
            int arr_size = arr_len(arr);
            struct arr_action_data_t *data = &GET_ACTION_DATA(action, struct arr_action_data_t);

            printf("min: %i, size: %i, max: %i\n", data->min_size, data->size, data->max_size);

            if(data->min_size < 0){
                if(*action == ACTION_FEARR){
                    for(int i = data->min_size + 1; i <= 0; i++){
                        printf("FEARR I: %i\n", i);
                        CASE_ACTION_PUSH(arr->values[-i]);
                    }
                }else if(*action == ACTION_BEARR){
                    for(int i = data->min_size + 1; i <= 0; i++){
                        printf("BEARR I: %i\n", i);
                        CASE_ACTION_PUSH(arr->values[arr_size + i]);
                    }
                }
            }

            runtime_inc_action(runtime);
            RET_IF_NZ(runtime_call_action_slice(runtime, action, data->action_slices));
            goto dont_inc_action;
        } case ACTION_FPUSHARR: case ACTION_BPUSHARR: {

            CASE_ACTION_POP(value0);
            CASE_ACTION_GET(value1);

            if(VALUE_IS_ERR(value0) || !(VALUE_IS_ARR(value1))){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            char *new_value = copy_value(value1);
            if(new_value == NULL){err_msg = "Could not allocate memory for copied value"; goto err;}

            struct arr_t *arr = GET_VALUE_ARR(new_value);

            bool shift = true;
            int set_pos = 0;
            if(*action == ACTION_BPUSHARR){
                shift = false;
                set_pos = arr->n_values;
            }

            if(arr_resize(arr, arr->n_values+1, shift) < 0){err_msg = "Could not allocate memory for resizing array"; goto err;}
            if(arr_set(arr, set_pos, value0)){err_msg = "Index out of bounds while setting array value"; goto err;}

            runtime->stack->value = new_value;

            break;
        } case ACTION_FPOPARR: case ACTION_BPOPARR: {
            // right now: front assumed

            CASE_ACTION_GET(value0);
            if(!(VALUE_IS_ARR(value0))){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); CASE_ACTION_PUSH_ERR(); break;}

            struct arr_t *arr = GET_VALUE_ARR(value0);
            if(arr_len(arr) < 1){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); CASE_ACTION_PUSH_ERR(); break;}

            char *new_value = copy_value(value0);
            if(new_value == NULL){err_msg = "Could not allocate memory for copied value"; goto err;}

            arr = GET_VALUE_ARR(new_value);

            bool shift = true;
            int get_pos = 0;
            if(*action == ACTION_BPOPARR){
                shift = false;
                get_pos = arr->n_values - 1;
            }

            char *value = arr_get(arr, get_pos);
            if(arr_resize(arr, arr->n_values-1, shift) < 0){err_msg = "Could not allocate memory for resizing array"; goto err;}

            runtime->stack->value = new_value;
            CASE_ACTION_PUSH(value);

            attach_value(value);
            break;
        } case ACTION_MKPAIR: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_POP(value1);

            if(VALUE_IS_ERR(value0) || VALUE_IS_ERR(value1)){CASE_ACTION_PUSH_ERR(); break;}

            char *new_value = make_value_pair(value0, value1);
            CASE_ACTION_MKVALUE(new_value);
            break;
        } case ACTION_BRKPAIR: {
            CASE_ACTION_POP(value0);

            if(!VALUE_IS_PAIR(value0)){CASE_ACTION_PUSH_ERR(); CASE_ACTION_PUSH_ERR(); break;}

            struct pair_t *pair = GET_VALUE_PAIR(value0);
            CASE_ACTION_PUSH(pair->nos);
            CASE_ACTION_PUSH(pair->tos);
            break;
        }

        case ACTION_SETARR: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_POP(value1);
            CASE_ACTION_GET(value2);

            if(
                !(VALUE_IS_INT(value0))
                || VALUE_IS_ERR(value1)
                || !(VALUE_IS_ARR(value2))
            ){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            int i = GET_VALUE_INT(value0)->i;

            char *new_value = copy_value(value2);
            if(new_value == NULL){err_msg = "Could not allocate memory for copied value"; goto err;}

            if(arr_set(GET_VALUE_ARR(new_value), i, value1) < 0){err_msg = "Could not allocate memory for setting value"; goto err;}
            runtime->stack->value = new_value;

            break;
        } case ACTION_GETARR: {
            CASE_ACTION_POP(value0)
            CASE_ACTION_GET(value1)

            if(!(VALUE_IS_INT(value0))){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}
            int i = GET_VALUE_INT(value0)->i;

            char *value = arr_get(GET_VALUE_ARR(value1), i);
            if(value == NULL){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            detach_value(value1);
            attach_value(value);
            runtime->stack->value = value;
            break;
        //} case ACTION_POPARR: {
        } case ACTION_LEN: {
            CASE_ACTION_POP(value0);

            if(!VALUE_IS_ARR(value0)){CASE_ACTION_PUSH_ERR(); break;}

            struct arr_t *arr = GET_VALUE_ARR(value0);
            char *value = make_value_int(arr->n_values);
            CASE_ACTION_MKVALUE(value);
            break;
        } case ACTION_CONCAT: {
            CASE_ACTION_POP(value0);
            CASE_ACTION_GET(value1);

            if(!VALUE_IS_ARR(value0) || !VALUE_IS_ARR(value1)){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}

            struct arr_t *arr0 = GET_VALUE_ARR(value0);
            struct arr_t *arr1 = GET_VALUE_ARR(value1);
            copy_value(value1);
            arr_concat(arr1, arr0);
            break;
        }

        #define CASE_ACTION_UNOP(op, T0, t1) { \
            CASE_ACTION_POP(value0); \
            if(GET_VALUE_TYPE(value0) != VALUE_TYPE_##T0){CASE_ACTION_PUSH_ERR(); break;} \
            char *new_value = make_value_##t1(op(GET_VALUE_##T0(value0))); \
            CASE_ACTION_MKVALUE(new_value); \
        }
        #define CASE_ACTION_BINOP(op, T0, t1) { \
            CASE_ACTION_POP(value0); CASE_ACTION_POP(value1); \
            if(GET_VALUE_TYPE(value0) != VALUE_TYPE_##T0 || GET_VALUE_TYPE(value1) != VALUE_TYPE_##T0) \
            {CASE_ACTION_PUSH_ERR(); break;} \
            char *new_value = make_value_##t1(op(GET_VALUE_##T0(value1), GET_VALUE_##T0(value0))); \
            CASE_ACTION_MKVALUE(new_value); \
        }
        #define CASE_ACTION_INT_UNOP(op) CASE_ACTION_UNOP(op, INT, int)
        #define CASE_ACTION_INT_BINOP(op) CASE_ACTION_BINOP(op, INT, int)
        #define CASE_ACTION_INT_CMP(op) CASE_ACTION_BINOP(op, INT, bool)
        #define CASE_ACTION_BOOL_UNOP(op) CASE_ACTION_UNOP(op, BOOL, bool)
        #define CASE_ACTION_BOOL_BINOP(op) CASE_ACTION_BINOP(op, BOOL, bool)
        case ACTION_EQ: {
            CASE_ACTION_POP(value0); CASE_ACTION_POP(value1);
            char *new_value = make_value_bool(value_eq(value1, value0));
            CASE_ACTION_MKVALUE(new_value); break;
        } case ACTION_NE: {
            CASE_ACTION_POP(value0); CASE_ACTION_POP(value1);
            char *new_value = make_value_bool(ternbool_not(value_eq(value1, value0)));
            CASE_ACTION_MKVALUE(new_value); break;
        } case ACTION_LT: {
            CASE_ACTION_INT_CMP(int_lt); break;
        } case ACTION_LE: {
            CASE_ACTION_INT_CMP(int_le); break;
        } case ACTION_GE: {
            CASE_ACTION_INT_CMP(int_ge); break;
        } case ACTION_GT: {
            CASE_ACTION_INT_CMP(int_gt); break;
        } case ACTION_POS: {
            CASE_ACTION_INT_UNOP(int_pos); break;
        } case ACTION_NEG: {
            CASE_ACTION_INT_UNOP(int_neg); break;
        } case ACTION_ADD: {
            CASE_ACTION_INT_BINOP(int_add); break;
        } case ACTION_SUB: {
            CASE_ACTION_INT_BINOP(int_sub); break;
        } case ACTION_MUL: {
            CASE_ACTION_INT_BINOP(int_mul); break;
        } case ACTION_DIV: {
            CASE_ACTION_POP(value0); CASE_ACTION_POP(value1);
            if(
                GET_VALUE_TYPE(value0) != VALUE_TYPE_INT ||
                GET_VALUE_TYPE(value1) != VALUE_TYPE_INT ||
                GET_VALUE_INT(value0)->i == 0
            ){CASE_ACTION_PUSH_ERR(); break;}
            char *new_value = make_value_int(int_div(GET_VALUE_INT(value1), GET_VALUE_INT(value0)));
            CASE_ACTION_MKVALUE(new_value);
            break;
        } case ACTION_MOD: {
            CASE_ACTION_POP(value0); CASE_ACTION_POP(value1);
            if(
                GET_VALUE_TYPE(value0) != VALUE_TYPE_INT ||
                GET_VALUE_TYPE(value1) != VALUE_TYPE_INT ||
                GET_VALUE_INT(value0)->i == 0
            ){CASE_ACTION_PUSH_ERR(); break;}
            char *new_value = make_value_int(int_mod(GET_VALUE_INT(value1), GET_VALUE_INT(value0)));
            CASE_ACTION_MKVALUE(new_value);
            break;
        } case ACTION_POW: {
            CASE_ACTION_INT_BINOP(int_pow); break;
        } case ACTION_NOT: {
            CASE_ACTION_BOOL_UNOP(ternbool_not); break;
        } case ACTION_AND: {
            CASE_ACTION_BOOL_BINOP(ternbool_and); break;
        } case ACTION_OR: {
            CASE_ACTION_BOOL_BINOP(ternbool_or); break;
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
        } case ACTION_IS_ARR: {
            CASE_ACTION_IS(VALUE_TYPE_ARR);
            break;
        } case ACTION_IS_PAIR: {
            CASE_ACTION_IS(VALUE_TYPE_PAIR);
            break;
        } case ACTION_IS_BOOL: {
            CASE_ACTION_IS(VALUE_TYPE_BOOL);
            break;
        } case ACTION_IS_ERR: {
            CASE_ACTION_IS(VALUE_TYPE_ERR);
            break;
        } case ACTION_IS_VOID: {
            CASE_ACTION_IS(VALUE_TYPE_VOID);
            break;
        }

        case ACTION_SRCINFO: {
            int *data = &GET_ACTION_DATA(action, int);
            runtime->code_row_i = data[0];
            break;
        }

        //case ACTION_REC: {

        case ACTION_STR2ARR: {
            CASE_ACTION_GET(value0);

            if(!VALUE_IS_STR(value0)){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}
            struct str_t *str = GET_VALUE_STR(value0);
            int len = str_len(str);

            char *new_value = make_value_arr(len);
            if(new_value == NULL){err_msg="Could not allocate memory for value"; goto err;}
            struct arr_t *new_arr = GET_VALUE_ARR(new_value);
            for(int i = 0; i < len; i++){
                int c_as_i = (int)(str->s[i]);
                char *new_int = make_value_int(c_as_i);
                if(new_int == NULL){err_msg="Could not allocate memory for value"; goto err;}
                new_arr->values[i] = new_int;
            }

            runtime->stack->value = new_value;
            break;
        } case ACTION_ARR2STR: {
            CASE_ACTION_GET(value0);

            if(!VALUE_IS_ARR(value0)){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}
            struct arr_t *arr = GET_VALUE_ARR(value0);
            int len = arr_len(arr);

            char *new_s = malloc(len + 1);
            if(new_s == NULL){err_msg="Could not allocate memory for string"; goto err;}
            new_s[len] = '\0';
            for(int i = 0; i < len; i++){
                char *value_int = arr->values[i];
                if(!VALUE_IS_INT(value_int) || GET_VALUE_INT(value_int)->i == 0){CASE_ACTION_DROP(); CASE_ACTION_PUSH_ERR(); break;}
                char i_as_c = (char)(GET_VALUE_INT(value_int)->i);
                new_s[i] = i_as_c;
            }

            char *new_value = make_value_str(new_s);
            if(new_value == NULL){err_msg="Could not allocate memory for value"; goto err;}

            runtime->stack->value = new_value;
            break;
        }

        default: {
            err_msg = "Action not implemented";
            goto err;
        }
    }

    return runtime_inc_action(runtime);

dont_inc_action:
    return 0;
err:
    printf("ERROR: In block starting row %i, at action ", runtime->code_row_i + 1);
    print_action(action);
    printf(": %s\n", err_msg);
    return -1;
}

