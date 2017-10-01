
#include <stdio.h>
#include <stdbool.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "state.h"
#include "value2.h"
#include "nametable.h"



#define FUS_STATE_VERBOSE_TEST 1



/***************
 * STATE STACK *
 ***************/

void fus_state_stack_entry_init(struct fus_state_stack_entry_t *entry){
    if(entry == NULL)return;
    entry->value = fus_value_void();
}

void fus_state_stack_entry_cleanup(struct fus_state_stack_entry_t *entry){
    if(entry == NULL)return;
    fus_value_detach(entry->value);
    fus_state_stack_entry_init(entry);
}

void fus_state_stack_init(struct fus_state_stack_t *stack){
    if(stack == NULL)return;
    stack->n_entries = 0;
    stack->entries_size = 0;
    stack->entries = NULL;
}

void fus_state_stack_cleanup(struct fus_state_stack_t *stack){
    if(stack == NULL)return;
    for(int i = 0; i < stack->n_entries; i++){
        fus_state_stack_entry_cleanup(&stack->entries[i]);
    }
    free(stack->entries);
    fus_state_stack_init(stack);
}

int fus_state_stack_resize(struct fus_state_stack_t *stack, int new_n_entries){

    if(new_n_entries > stack->entries_size){
        /* reallocate stack->entries, doubling its length */

        const int default_initial_size = 1;
        int new_entries_size = stack->entries_size > 0?
            stack->entries_size * 2: default_initial_size;

        struct fus_state_stack_entry_t *new_entries = realloc(
            stack->entries, sizeof(*new_entries) * new_entries_size);
        if(new_entries == NULL)return 1;

        for(int i = stack->entries_size; i < new_entries_size; i++){
            fus_state_stack_entry_init(&new_entries[i]);
        }

        stack->entries = new_entries;
        stack->entries_size = new_entries_size;
    }

    int diff = new_n_entries - stack->n_entries;
    if(diff < 0){
        for(int i = stack->n_entries + diff; i < stack->n_entries; i++){
            fus_state_stack_entry_cleanup(&stack->entries[i]);
        }
    }

    stack->n_entries = new_n_entries;
    return 0;
}

void fus_state_stack_entry_get(struct fus_state_stack_entry_t *entry, struct fus_value_t *value_ptr){
    *value_ptr = entry->value;
    fus_value_attach(entry->value);
}

void fus_state_stack_entry_set(struct fus_state_stack_entry_t *entry, struct fus_value_t value){
    entry->value = value;
    fus_value_attach(value);
}

void fus_state_stack_get(struct fus_state_stack_t *stack, int i, struct fus_value_t *value_ptr){
    fus_state_stack_entry_get(&stack->entries[i], value_ptr);
}

void fus_state_stack_set(struct fus_state_stack_t *stack, int i, struct fus_value_t value){
    fus_state_stack_entry_set(&stack->entries[i], value);
}

int fus_state_stack_push(struct fus_state_stack_t *stack, struct fus_value_t value){
    int old_n_entries = stack->n_entries;
    int new_n_entries = old_n_entries + 1;
    if(fus_state_stack_resize(stack, new_n_entries))return 1;
    fus_state_stack_set(stack, new_n_entries - 1, value);
    return 0;
}

int fus_state_stack_pop(struct fus_state_stack_t *stack, struct fus_value_t *value_ptr){
    int old_n_entries = stack->n_entries;
    if(old_n_entries < 1){
        return 1;
    }
    int new_n_entries = old_n_entries - 1;
    struct fus_value_t value = stack->entries[old_n_entries - 1].value;
    fus_value_attach(value);
    if(fus_state_stack_resize(stack, new_n_entries)){
        fus_value_detach(value);
        return 1;
    }
    *value_ptr = value;
    return 0;
}

void fus_state_stack_print(FILE *file, struct fus_state_stack_t *stack){
    fprintf(file, "state_stack");
    if(stack == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " %i / %i entries", stack->n_entries, stack->entries_size);
}





/*************
 * STATE ENV *
 *************/

void fus_state_env_entry_init(struct fus_state_env_entry_t *entry){
    if(entry == NULL)return;
    entry->sym_i = -1;
    entry->value = fus_value_void();
}

void fus_state_env_entry_cleanup(struct fus_state_env_entry_t *entry){
    if(entry == NULL)return;
    fus_value_detach(entry->value);
    fus_state_env_entry_init(entry);
}


void fus_state_env_init(struct fus_state_env_t *env){
    if(env == NULL)return;
    env->n_entries = 0;
    env->entries_size = 0;
    env->entries = NULL;
}

void fus_state_env_cleanup(struct fus_state_env_t *env){
    if(env == NULL)return;
    for(int i = 0; i < env->n_entries; i++){
        fus_state_env_entry_cleanup(&env->entries[i]);
    }
    free(env->entries);
    fus_state_env_init(env);
}


int fus_state_env_resize(struct fus_state_env_t *env, int new_n_entries){

    if(new_n_entries > env->entries_size){
        /* reallocate env->entries, doubling its length */
        int new_entries_size = env->entries_size * 2;
        struct fus_state_env_entry_t *new_entries = realloc(
            env->entries, sizeof(*new_entries) * new_entries_size);
        if(new_entries == NULL)return 1;

        for(int i = env->entries_size; i < new_entries_size; i++){
            fus_state_env_entry_init(&new_entries[i]);
        }

        env->entries = new_entries;
        env->entries_size = new_entries_size;
    }

    int diff = new_n_entries - env->n_entries;
    if(diff < 0){
        for(int i = env->n_entries + diff; i < env->n_entries; i++){
            fus_state_env_entry_cleanup(&env->entries[i]);
        }
    }

    env->n_entries = new_n_entries;
    return 0;
}

void fus_state_env_print(FILE *file, struct fus_state_env_t *env){
    fprintf(file, "state_env");
    if(env == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " %i / %i entries", env->n_entries, env->entries_size);
}









/*********
 * STATE *
 *********/


void fus_state_init(struct fus_state_t *state, FILE *stderr, struct fus_nametable_t *nametable){
    if(state == NULL)return;
    state->stderr = stderr;
    state->nametable = nametable;
    fus_state_stack_init(&state->stack);
    fus_state_env_init(&state->var_env);
    fus_state_env_init(&state->upval_env);
}

void fus_state_cleanup(struct fus_state_t *state){
    if(state == NULL)return;
    fus_state_stack_cleanup(&state->stack);
    fus_state_env_cleanup(&state->var_env);
    fus_state_env_cleanup(&state->upval_env);
}

void fus_state_print(struct fus_state_t *state, FILE *file){
    fprintf(file, "state");
    if(state == NULL){fprintf(file, " NULL"); return;}
    if(state->errors > 0){
        fprintf(file, " errors=%i last_error=(%s)",
            state->errors,
            string_or_NULL(state->last_error)
        );
    }
    fprintf(file, " stack=(");
    fus_state_stack_print(file, &state->stack);
    fprintf(file, ") var_env=(");
    fus_state_env_print(file, &state->var_env);
    fprintf(file, ") upval_env=(");
    fus_state_env_print(file, &state->upval_env);
    fprintf(file, ")");
}

void fus_state_error(struct fus_state_t *state, const char *caller, const char *error){
    state->errors += 1;
    state->last_error = error;
    fprintf(state->stderr, "STATE ERROR: %s: ", caller);
    fus_state_print(state, state->stderr);
    fprintf(state->stderr, "\n");
}

void fus_state_error_caller(struct fus_state_t *state, const char *caller){
    /* For when the error was already reported by a lower-level function, but
    the caller of that function wants to provide additional information about
    the error */
    fprintf(state->stderr, "STATE ERROR: ...called from: %s\n", caller);
}

void fus_state_reset_errors(struct fus_state_t *state){
    state->errors = 0;
    state->last_error = NULL;
}

const char *fus_state_pop_last_error(struct fus_state_t *state){
    const char *last_error = state->last_error;
    fus_state_reset_errors(state);
    return last_error;
}

int fus_state_assert_stack_size(struct fus_state_t *state, const char *caller, int size){
    if(state->stack.n_entries < size){
        fus_state_error(state, caller, "Stack too small");
        return 1;
    }
    return 0;
}

int fus_state_push(struct fus_state_t *state, struct fus_value_t value){
    if(fus_state_stack_push(&state->stack, value)){
        fus_state_error(state, __func__, "Could not push value to stack");
        return 1;
    }
    return 0;
}

int fus_state_pop(struct fus_state_t *state, struct fus_value_t *value_ptr){
    if(fus_state_stack_pop(&state->stack, value_ptr)){
        fus_state_error(state, __func__, "Could not pop value from stack");
        return 1;
    }
    return 0;
}



/*************
 * STACK OPS *
 *************/

int fus_state_dup(struct fus_state_t *state){
    if(fus_state_assert_stack_size(state, __func__, 1))return 1;

    struct fus_value_t value = fus_value_void();
    fus_state_stack_get(&state->stack, state->stack.n_entries - 1, &value);
    if(!fus_value_is_valid(value)){
        fus_state_error(state, __func__, "Could not get value from stack");
        return 1;
    }

    if(fus_state_stack_push(&state->stack, value)){
        fus_state_error(state, __func__, "Could not push value to stack");
        return 1;
    }

    return 0;
}

int fus_state_drop(struct fus_state_t *state){
    struct fus_value_t value = fus_value_void();
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not drop value from stack");
        return 1;
    }
    return 0;
}

int fus_state_swap(struct fus_state_t *state){
    if(fus_state_assert_stack_size(state, __func__, 2))return 1;
    int size = state->stack.n_entries;
    struct fus_state_stack_entry_t entry0 = state->stack.entries[size - 1];
    struct fus_state_stack_entry_t entry1 = state->stack.entries[size - 2];
    state->stack.entries[size - 1] = entry1;
    state->stack.entries[size - 2] = entry0;
    return 0;
}



/********
 * VOID *
 ********/

int fus_state_push_void(struct fus_state_t *state){
    struct fus_value_t value = fus_value_void();
    if(fus_state_push(state, value)){
        fus_state_error_caller(state, __func__);
        return 1;
    }
    return 0;
}

int fus_state_pop_void(struct fus_state_t *state){
    struct fus_value_t value = fus_value_void();
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not pop int void from stack");
        return 1;
    }

    if(value.type != FUS_TYPE_VOID){
        fus_state_error(state, __func__, "Popped a non-void value");
        fus_value_detach(value);
        return 1;
    }
    fus_value_detach(value);
    return 0;
}

int fus_state_is_void(struct fus_state_t *state){
    struct fus_value_t value = fus_value_void();
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not pop value from stack");
        // fus_value_detach(value) ...????
        return 1;
    }
    struct fus_value_t value_is = fus_value_bool(value.type == FUS_TYPE_VOID);
    if(fus_state_stack_push(&state->stack, value_is)){
        fus_state_error(state, __func__, "Could not push value to stack");
        return 1;
    }
    fus_value_detach(value);
    return 0;
}



/*******
 * INT *
 *******/

int fus_state_push_int(struct fus_state_t *state, int i){
    struct fus_value_t value = fus_value_int(i);
    if(fus_state_push(state, value)){
        fus_state_error_caller(state, __func__);
        return 1;
    }
    return 0;
}

int fus_state_pop_int(struct fus_state_t *state, int *i){
    struct fus_value_t value = fus_value_void();
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not pop int value from stack");
        return 1;
    }

    if(value.type != FUS_TYPE_INT){
        /* NOTE: This won't work with bigints! */
        fus_state_error(state, __func__, "Popped a non-int value");
        fus_value_detach(value);
        return 1;
    }
    *i = value.u.i; /* NOTE: Replace with some kind of API call?.. fus_value_int_int() ?.. */
    fus_value_detach(value);
    return 0;
}



/********
 * BOOL *
 ********/

int fus_state_push_bool(struct fus_state_t *state, bool b){
    struct fus_value_t value = fus_value_bool(b);
    if(fus_state_push(state, value)){
        fus_state_error_caller(state, __func__);
        return 1;
    }
    return 0;
}

int fus_state_pop_bool(struct fus_state_t *state, bool *b){
    struct fus_value_t value = fus_value_void();
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not pop int value from stack");
        return 1;
    }

    if(value.type != FUS_TYPE_BOOL){
        fus_state_error(state, __func__, "Popped a non-bool value");
        fus_value_detach(value);
        return 1;
    }
    *b = value.u.b;
    fus_value_detach(value);
    return 0;
}



/******************
 * TEST UTILITIES *
 ******************/

void fus_state_test_title(const char *title){
#if FUS_STATE_VERBOSE_TEST >= 1
    printf("\n");
    printf("# %s:\n", title);
#endif
}


/**************
 * TEST SUITE *
 **************/

int fus_state_test_suite(){
    struct fus_nametable_t *nametable = fus_nametable_create();
    struct fus_state_t state;

    fus_state_init(&state, stderr, nametable);

    fus_state_test_title("push/pop various values");

    #define TEST_POP(CTYPE, FUSTYPE, fmt, expected) { \
        int e; CTYPE i; \
        e=fus_state_pop_##FUSTYPE(&state, &i); \
        printf("%i POPPED " #FUSTYPE ": " fmt " EXPECTED: %i   ", e, i, expected); \
        if(e || i != expected){printf("*** FAIL\n"); return 1;} \
        else{printf("OK\n");} \
    }
    #define TEST_POP_FAIL(CTYPE, FUSTYPE) { \
        int e; CTYPE i; \
        e=fus_state_pop_##FUSTYPE(&state, &i); \
        printf("%i POPPED " #FUSTYPE " (EXPECT FAIL)   ", e); \
        if(!e){printf("*** FAIL\n"); return 1;} \
        else{printf("OK\n");} \
        fus_state_reset_errors(&state); \
    }
    #define TEST_POP_VOID() { \
        int e; \
        e=fus_state_pop_void(&state); \
        printf("%i POPPED VOID   ", e); \
        if(e){printf("*** FAIL\n"); return 1;} \
        else{printf("OK\n");} \
    }

    fus_state_push_int(&state, 1);
    fus_state_push_int(&state, 2);
    fus_state_push_bool(&state, true);
    fus_state_push_bool(&state, false);
    fus_state_push_void(&state);
    fus_state_push_int(&state, 3);

    TEST_POP(int, int, "%i", 3);
    TEST_POP_VOID();
    TEST_POP(bool, bool, "%i", false);
    TEST_POP(bool, bool, "%i", true);
    TEST_POP(int, int, "%i", 2);
    TEST_POP(int, int, "%i", 1);
    TEST_POP_FAIL(int, int);


    fus_state_test_title("is_ various values");

    fus_state_push_void(&state);
    fus_state_is_void(&state);
    TEST_POP(bool, bool, "%i", true);

    fus_state_push_int(&state, 5);
    fus_state_is_void(&state);
    TEST_POP(bool, bool, "%i", false);


    fus_state_test_title("fus_state_print at exit");
    fus_state_print(&state, stdout);
    printf("\n");

    fus_state_cleanup(&state);
    fus_nametable_destroy(nametable);

    return 0;
}

