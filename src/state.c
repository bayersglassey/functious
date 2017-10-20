
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "action_info.h"
#include "state.h"
#include "value.h"
#include "nametable.h"



/*******************
 * STATE INTERNALS *
 *******************/


void fus_state_init(struct fus_state_t *state, FILE *stderr, struct fus_nametable_t *nametable){
    if(state == NULL)return;
    state->stderr = stderr;
    state->nametable = nametable;
    fus_state_reset_errors(state);
    fus_state_stack_init(&state->stack);
    fus_state_stack_init(&state->var_env);
    fus_state_stack_init(&state->upval_env);

    fus_action_infos_init(state->action_infos);
}

void fus_state_cleanup(struct fus_state_t *state){
    if(state == NULL)return;
    fus_state_stack_cleanup(&state->stack);
    fus_state_stack_cleanup(&state->var_env);
    fus_state_stack_cleanup(&state->upval_env);

    fus_action_infos_cleanup(state->action_infos);
}

void fus_state_print(struct fus_state_t *state, FILE *file){
    fprintf(file, "state");
    if(state == NULL){fprintf(file, " NULL"); return;}
    if(state->n_errors > 0){
        fprintf(file, " errors=%i last_error=(%s)",
            state->n_errors,
            string_or_NULL(state->last_error)
        );
    }
    fprintf(file, " stack=(");
    fus_state_stack_print(file, &state->stack);
    fprintf(file, ") var_env=(");
    fus_state_stack_print(file, &state->var_env);
    fprintf(file, ") upval_env=(");
    fus_state_stack_print(file, &state->upval_env);
    fprintf(file, ")");
}

void fus_state_error(struct fus_state_t *state, const char *caller, const char *error){
    state->n_errors += 1;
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
    state->n_errors = 0;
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



/********
 * REPR *
 ********/

void fus_state_repr(FILE *f, struct fus_state_t *state, int indent, int depth, bool is_fusb){
    if(!indent)fus_repr_tabs(f, indent, depth);
    for(int i = 0; i < state->stack.n_entries; i++){
        if(i > 0)fus_repr_separator(f, indent, depth);
        fus_value_repr(f, state->stack.entries[i].value, indent, 0, is_fusb);
    }
}


/******************************
 * SIGNATURE-GENERATED ACTION *
 ******************************/

/* !!! UNDER CONSTRUCTION!!! */

int fus_state_action(struct fus_state_t *state, struct fus_action_info_t *action_info){
    bool match = fus_state_stack_match_signature(&state->stack, action_info->signature_in);
    if(!match){
        fus_state_error(state, __func__, "Stack signature mismatch");
        return 1;
    }

    /* We need to get the length of the signatures, because for instance that's
    how the "stack effect" is determined (and we'll use that to resize the stack) */

    struct fus_state_stack_t *stack = &state->stack;
    struct fus_value_t ins[3];
    struct fus_value_t outs[3];

    /* Copy the "ins" to a local array */
    {
        const char *signature_in = action_info->signature_in;
        char c;
        for(int i = 0; c = signature_in[i], c != '\0'; i++){
            struct fus_value_t value = stack->entries[stack->n_entries - 1 - i].value;
            ins[i] = value;
        }
    }

    /* Resize state->stack to whatever it's supposed to be, without doing any detaches... */

    {
        /* Overwrite state->stack entries  */
        const char *signature_out = action_info->signature_out;
        char c;
        for(int i = 0; c = signature_out[i], c != '\0'; i++){
            struct fus_value_t value;
            if(c >= '0' && c <= '9'){
                int index = c - '0';
                struct fus_state_stack_entry_t *entry = &stack->entries[stack->n_entries - 1 - index];
                value = entry->value;
                fus_value_attach(value, 1);
            }else{
                /* NOTE: Instead of pushing voids on '*', we could do nothing?.. */
                enum fus_type_e type = c == '*'? FUS_TYPE_VOID: fus_type_from_c(c);
                value = fus_value(type);
            }
            stack->entries[stack->n_entries - i].value = value;
        }
    }

    /* Call the callback */
    if(action_info->callback != NULL){

        /* NOTE: This is just for debugging purposes until we figure out how
        to pass code to this function: */
        int args[3] = {0, 0, 0};

        RET_IF_NZ((*action_info->callback)(state, ins, outs, args))
    }

    /* Detach the "ins" in the local array */

    return 0;
}


/*************
 * STACK OPS *
 *************/

int fus_state_dup(struct fus_state_t *state){
    if(fus_state_assert_stack_size(state, __func__, 1))return 1;

    struct fus_value_t value = fus_value_void(0);
    fus_state_stack_get(&state->stack, state->stack.n_entries - 1, &value);

    if(fus_state_stack_push(&state->stack, value)){
        fus_state_error(state, __func__, "Could not push value to stack");
        return 1;
    }

    return 0;
}

int fus_state_drop(struct fus_state_t *state){
    struct fus_value_t value = fus_value_void(0);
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



/*****************
 * VAR/UPVAL OPS *
 *****************/

int fus_state_vars_resize(struct fus_state_t *state, int n_vars){
    if(fus_state_stack_resize(&state->var_env, n_vars)){
        fus_state_error(state, __func__, "Could not resize var_env");
        return 1;
    }
    return 0;
}

int fus_state_getvar(struct fus_state_t *state, int i){
    struct fus_value_t value = fus_value_void(0);
    if(i < 0 || i >= state->var_env.n_entries){
        fus_state_error(state, __func__, "Could not get value from var_env: index out of range");
        return 1;
    }
    fus_state_stack_get(&state->var_env, i, &value);
    if(fus_state_stack_push(&state->stack, value)){
        fus_state_error(state, __func__, "Could not push value to stack");
        return 1;
    }
    return 0;
}

int fus_state_setvar(struct fus_state_t *state, int i){
    struct fus_value_t value = fus_value_void(0);
    if(fus_state_stack_pop(&state->stack, &value)){
        fus_state_error(state, __func__, "Could not drop value from stack");
        return 1;
    }
    if(i < 0 || i >= state->var_env.n_entries){
        fus_state_error(state, __func__, "Could not set value to var_env: index out of range");
        return 1;
    }
    fus_state_stack_set(&state->var_env, i, value);
    return 0;
}



/*****
 * T *
 *****/

#define DEFINE_STATE_FUNCTIONS(FUS_T, fus_t, t_uu, uu) \
    \
    int fus_state_push_##fus_t(struct fus_state_t *state, t_uu uu){ \
        struct fus_value_t value = fus_value_##fus_t(uu); \
        if(fus_state_push(state, value)){ \
            fus_state_error_caller(state, __func__); \
            return 1; \
        } \
        return 0; \
    } \
    \
    int fus_state_pop_##fus_t(struct fus_state_t *state, t_uu *uu){ \
        if(fus_state_assert_stack_size(state, __func__, 1))return 1; \
        struct fus_value_t value = fus_value_void(0); \
        if(fus_state_stack_pop(&state->stack, &value)){ \
            fus_state_error(state, __func__, "Could not pop " #fus_t " value from stack"); \
            return 1; \
        } \
        \
        if(value.type != FUS_TYPE_##FUS_T){ \
            fus_state_error(state, __func__, "Popped a non-" #fus_t " value"); \
            fus_value_detach(value, 1); \
            return 1; \
        } \
        *uu = value.u.uu; \
        return 0; \
    } \
    \
    int fus_state_is_##fus_t(struct fus_state_t *state){ \
        struct fus_value_t value = fus_value_void(0); \
        if(fus_state_stack_pop(&state->stack, &value)){ \
            fus_state_error(state, __func__, "Could not pop " #fus_t " value from stack"); \
            /* fus_value_detach(value, 1) ...???? */ \
            return 1; \
        } \
        struct fus_value_t value_is = fus_value_bool(value.type == FUS_TYPE_##FUS_T); \
        if(fus_state_stack_push(&state->stack, value_is)){ \
            fus_state_error(state, __func__, "Could not push value to stack"); \
            return 1; \
        } \
        fus_value_detach(value, 1); \
        return 0; \
    } \




DEFINE_STATE_FUNCTIONS(VOID, void, int, v)
DEFINE_STATE_FUNCTIONS(BOOL, bool, bool, b)
DEFINE_STATE_FUNCTIONS(INT, int, int, i)
DEFINE_STATE_FUNCTIONS(SYM, sym, int, y)
DEFINE_STATE_FUNCTIONS(BIGINT, bigint, struct fus_bigint_t *, bi)
DEFINE_STATE_FUNCTIONS(STR, str, struct fus_str_t *, s)
DEFINE_STATE_FUNCTIONS(ARR, arr, struct fus_arr_t *, a)
DEFINE_STATE_FUNCTIONS(ERR, err, struct fus_err_t *, e)
DEFINE_STATE_FUNCTIONS(OBJ, obj, struct fus_obj_t *, o)
DEFINE_STATE_FUNCTIONS(FUN, fun, struct fus_fun_t *, f)


/*******
 * ARR *
 *******/

int fus_state_arr_len(struct fus_state_t *state){
    struct fus_arr_t *a;
    int len;
    if(
        fus_state_pop_arr(state, &a) ||
        (fus_arr_len(a, &len), fus_state_push_int(state, len))
    ){
        fus_state_error_caller(state, __func__);
        return 1;
    }

    return 0;
}


int fus_state_arr_push_l(struct fus_state_t *state){
    struct fus_arr_t *a;
    struct fus_value_t value;

    int step = 0;
    if(
        (step++, fus_state_pop(state, &value)) ||
        (step++, fus_state_pop_arr(state, &a)) ||
        (step++, fus_arr_alloc(&a)) ||
        (step++, fus_arr_push_l(a, value)) ||
        (step++, fus_state_push_arr(state, a))
    ){
        fprintf(stderr, "Failed on step %i\n", step);
        fus_state_error(state, __func__, "TODO: use varargs to get the step into this error message?..");
        return 1;
    }

    return 0;
}

int fus_state_arr_pop_l(struct fus_state_t *state){
    struct fus_arr_t *a;
    struct fus_value_t value;

    int step = 0;
    if(
        (step++, fus_state_pop_arr(state, &a)) ||
        (step++, fus_arr_alloc(&a)) ||
        (step++, fus_arr_pop_l(a, &value)) ||
        (step++, fus_state_push_arr(state, a)) ||
        (step++, fus_state_push(state, value))
    ){
        fprintf(stderr, "Failed on step %i\n", step);
        fus_state_error(state, __func__, "TODO: use varargs to get the step into this error message?..");
        return 1;
    }

    return 0;
}


int fus_state_arr_push_r(struct fus_state_t *state){
    struct fus_arr_t *a;
    struct fus_value_t value;

    int step = 0;
    if(
        (step++, fus_state_pop(state, &value)) ||
        (step++, fus_state_pop_arr(state, &a)) ||
        (step++, fus_arr_alloc(&a)) ||
        (step++, fus_arr_push_r(a, value)) ||
        (step++, fus_state_push_arr(state, a))
    ){
        fprintf(stderr, "Failed on step %i\n", step);
        fus_state_error(state, __func__, "TODO: use varargs to get the step into this error message?..");
        return 1;
    }

    return 0;
}

int fus_state_arr_pop_r(struct fus_state_t *state){
    struct fus_arr_t *a;
    struct fus_value_t value;

    int step = 0;
    if(
        (step++, fus_state_pop_arr(state, &a)) ||
        (step++, fus_arr_alloc(&a)) ||
        (step++, fus_arr_pop_r(a, &value)) ||
        (step++, fus_state_push_arr(state, a)) ||
        (step++, fus_state_push(state, value))
    ){
        fprintf(stderr, "Failed on step %i\n", step);
        fus_state_error(state, __func__, "TODO: use varargs to get the step into this error message?..");
        return 1;
    }

    return 0;
}

