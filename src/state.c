
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "util/util.h"
#include "util/string_utils.h"
#include "action_info.h"
#include "state.h"
#include "code.h"
#include "state_stack.h"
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

#define DEBUG_STATE_ACTION false

int fus_state_action(struct fus_state_t *state, struct fus_action_info_t *action_info, union fus_codepoint_u *args){
    struct fus_state_stack_t *stack = &state->stack;

    int signature_in_len = action_info->signature_in_len;
    const char *signature_in = action_info->signature_in;
    int signature_out_len = action_info->signature_out_len;
    const char *signature_out = action_info->signature_out;

    struct fus_value_t ins[3];
    struct fus_value_t outs[3];

    if(DEBUG_STATE_ACTION){
        printf("\n");
        printf("~~~ "); fus_action_info_print(stdout, action_info); printf("\n");
        printf("~ STACK @ START: "); fus_state_repr(stdout, state, 0, 0, true); printf("\n");
    }

    /* Make sure stack has correct signature */
    {
        bool match = fus_state_stack_match_signature(stack, signature_in);
        if(!match){
            fus_state_error(state, __func__, "Stack signature mismatch");
            return 1;
        }
    }

    /* Copy the "ins" to a local array */
    {
        for(int i = 0; i < signature_in_len; i++){
            struct fus_value_t *value = &stack->entries[stack->n_entries - 1 - i].value;
            ins[i] = *value;

            /* void it so it doesn't get detached by the stack resize */
            *value = fus_value_void(0);
        }
    }

    /* Resize state->stack to whatever it's supposed to be, without doing any detaches... */
    {
        RET_IF_NZ(fus_state_stack_resize(stack, stack->n_entries - signature_in_len + signature_out_len));
    }

    /* Set up the "outs" according to the signature */
    {
        if(DEBUG_STATE_ACTION){printf("~ SETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            char c = signature_out[i];
            struct fus_value_t value;
            if(c >= '0' && c <= '9'){
                int in_i = c - '0';
                value = ins[in_i];
                fus_value_attach(value, 1);
            }else{
                /* NOTE: Instead of pushing voids on '*', we could do nothing?.. */
                enum fus_type_e type = c == '*'? FUS_TYPE_VOID: fus_type_from_c(c);
                value = fus_value(type);
            }
            if(DEBUG_STATE_ACTION){printf("~  %c: ", c); fus_value_repr(stdout, value, 0, 0, true); printf("\n");}
            outs[i] = value;
        }
    }

    /* Call the callback */
    if(action_info->callback != NULL){
        RET_IF_NZ((*action_info->callback)(state, ins, outs, args))
    }

    /* Detach the "ins" */
    {
        for(int i = 0; i < signature_in_len; i++){
            fus_value_detach(ins[i], 1);
        }
    }

    /* Write the "outs" back onto the stack */
    /* !!! NOTE: We only have to do this because stack is using "entries"
    instead of raw values... turn state_stack code into a macro so it can use
    raw values for stack, entries for env?.. */
    {
        if(DEBUG_STATE_ACTION){printf("~ GETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            if(DEBUG_STATE_ACTION){printf("~  "); fus_value_repr(stdout, outs[i], 0, 0, true); printf("\n");}
            stack->entries[stack->n_entries - 1 - i].value = outs[i];
        }
    }

    if(DEBUG_STATE_ACTION){printf("~ STACK @ END: "); fus_state_repr(stdout, state, 0, 0, true); printf("\n");}

    return 0;
}


/*************
 * STACK OPS *
 *************/

int fus_state_dup(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_DUP], NULL);
}
int fus_state_drop(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_DROP], NULL);
}
int fus_state_swap(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_SWAP], NULL);
}
int fus_state_nip(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_NIP], NULL);
}
int fus_state_tuck(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_TUCK], NULL);
}
int fus_state_over(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_OVER], NULL);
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
    union fus_codepoint_u args[1]; args[0].arg = i;
    return fus_state_action(state, &state->action_infos[FUS_ACTION_GETVAR], args);
}
int fus_state_setvar(struct fus_state_t *state, int i){
    union fus_codepoint_u args[1]; args[0].arg = i;
    return fus_state_action(state, &state->action_infos[FUS_ACTION_SETVAR], args);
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
    return fus_state_action(state, &state->action_infos[FUS_ACTION_ARR_LEN], NULL);
}
int fus_state_arr_push_l(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_ARR_PUSH_L], NULL);
}
int fus_state_arr_pop_l(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_ARR_POP_L], NULL);
}
int fus_state_arr_push_r(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_ARR_PUSH_R], NULL);
}
int fus_state_arr_pop_r(struct fus_state_t *state){
    return fus_state_action(state, &state->action_infos[FUS_ACTION_ARR_POP_R], NULL);
}
