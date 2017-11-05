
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
 * FRAME INTERNALS *
 *******************/

void fus_frame_init(struct fus_frame_t *frame, struct fus_code_t *code, struct fus_state_stack_t *upval_env){
    if(frame == NULL)return;
    frame->code_index = 0;
    frame->code = code;
    fus_state_stack_init(&frame->stack);
    fus_state_stack_init(&frame->var_env);
    if(upval_env != NULL){
        frame->upval_env = *upval_env;
    }else{
        fus_state_stack_init(&frame->upval_env);
    }
}

void fus_frame_cleanup(struct fus_frame_t *frame){
    if(frame == NULL)return;
    fus_state_stack_cleanup(&frame->stack);
    fus_state_stack_cleanup(&frame->var_env);
    // fus_state_stack_cleanup(&frame->upval_env);
}

void fus_frame_clear(struct fus_frame_t *frame){
    if(frame == NULL)return;
    fus_state_stack_clear(&frame->stack);
    fus_state_stack_clear(&frame->var_env);
    // fus_state_stack_clear(&frame->upval_env);
}

void fus_frame_print(struct fus_frame_t *frame, FILE *file){
    fprintf(file, "frame");
    if(frame == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " stack=(");
    fus_state_stack_print(file, &frame->stack);
    fprintf(file, ") var_env=(");
    fus_state_stack_print(file, &frame->var_env);
    fprintf(file, ") upval_env=(");
    fus_state_stack_print(file, &frame->upval_env);
    fprintf(file, ")");
}


/*******************
 * STATE INTERNALS *
 *******************/


void fus_state_init(struct fus_state_t *state, FILE *stderr, struct fus_nametable_t *nametable){
    if(state == NULL)return;
    state->stderr = stderr;
    state->nametable = nametable;

    state->n_frames = 0;
    state->frames_size = 0;
    state->frames = NULL;

    fus_state_reset_errors(state);
    fus_action_infos_init(state->action_infos);
}

void fus_state_cleanup(struct fus_state_t *state){
    if(state == NULL)return;
    for(int i = 0; i < state->n_frames; i++){
        fus_frame_cleanup(&state->frames[i]);
    }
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
    for(int i = 0; i < state->n_frames; i++){
        fprintf(file, " ");
        fus_frame_print(&state->frames[i], file);
    }
}


int fus_state_push_frame(struct fus_state_t *state, struct fus_code_t *code, struct fus_state_stack_t *upval_env){
    int new_n_frames = state->n_frames + 1;
    if(new_n_frames > state->frames_size){
        struct fus_frame_t *new_frames = realloc(state->frames, sizeof(*new_frames) * new_n_frames);
        if(new_frames == NULL)return 1;
        state->frames = new_frames;
        state->frames_size = new_n_frames;
    }
    state->n_frames = new_n_frames;
    fus_frame_init(&state->frames[new_n_frames - 1], code, upval_env);
    return 0;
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



/********
 * REPR *
 ********/

void fus_state_repr(FILE *f, struct fus_state_t *state, int indent, int depth, bool is_fusb){
    if(state->n_frames <= 0)return;
    struct fus_frame_t *frame = &state->frames[state->n_frames - 1];

    if(!indent)fus_repr_tabs(f, indent, depth);
    for(int i = 0; i < frame->stack.n_values; i++){
        if(i > 0)fus_repr_separator(f, indent, depth);
        fus_value_repr(f, frame->stack.values[i], indent, 0, is_fusb);
    }
}


/******************************
 * SIGNATURE-GENERATED ACTION *
 ******************************/

#define DEBUG_STATE_ACTION false

int fus_state_action(struct fus_state_t *state, enum fus_action_e action, union fus_codepoint_u *args){
    if(state->n_frames <= 0){
        fprintf(stderr, "%s: state has no frames\n", __func__);
        return 2;
    }
    struct fus_frame_t *frame = &state->frames[state->n_frames - 1];

    struct fus_state_stack_t *stack = &frame->stack;
    struct fus_action_info_t *action_info = &state->action_infos[action];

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
        bool match = fus_state_stack_match_signature(stack, signature_in_len, signature_in);
        if(!match){
            fus_state_error(state, __func__, "Stack signature mismatch");
            return 1;
        }
    }

    /* Copy the "ins" to a local array */
    {
        for(int i = 0; i < signature_in_len; i++){
            struct fus_value_t *value = &stack->values[stack->n_values - 1 - i];
            ins[i] = *value;

            /* void it so it doesn't get detached by the stack resize */
            *value = fus_value_void(0);
        }
    }

    /* Resize frame->stack to whatever it's supposed to be, without doing any detaches... */
    {
        RET_IF_NZ(fus_state_stack_resize(stack, stack->n_values - signature_in_len + signature_out_len));
    }

    /* Set up the "outs" according to the signature */
    {
        if(DEBUG_STATE_ACTION){printf("~ SETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            char c = signature_out[signature_out_len - 1 - i];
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
        RET_IF_NZ((*action_info->callback)(state, frame, ins, outs, args))
    }

    /* Detach the "ins" */
    {
        for(int i = 0; i < signature_in_len; i++){
            fus_value_detach(ins[i], 1);
        }
    }

    /* Write the "outs" back onto the stack */
    /* !!! NOTE: We only have to do this because we're trying to treat the stack as
    an array indexed with positive numbers, and TOS at 0.
    In fact, the stack grows to the right, and is indexed with negative numbers.
    So instead of ins[3], outs[3], we should just use pointers or something. */
    {
        if(DEBUG_STATE_ACTION){printf("~ GETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            if(DEBUG_STATE_ACTION){printf("~  "); fus_value_repr(stdout, outs[i], 0, 0, true); printf("\n");}
            stack->values[stack->n_values - 1 - i] = outs[i];
        }
    }

    if(DEBUG_STATE_ACTION){printf("~ STACK @ END: "); fus_state_repr(stdout, state, 0, 0, true); printf("\n");}

    return 0;
}

int fus_state_step(struct fus_state_t *state){
    if(state->n_frames <= 0){
        fprintf(stderr, "%s: state has no frames\n", __func__);
        return 2;
    }
    struct fus_frame_t *frame = &state->frames[state->n_frames - 1];
    struct fus_code_t *code = frame->code;
    if(code == NULL){
        fprintf(stderr, "%s: frame has no code\n", __func__);
        return 2;
    }
    if(frame->code_index
        >= code->n_codepoints){
        fprintf(stderr, "%s: frame's code index is past end of code\n", __func__);
        return 2;
    }
    enum fus_action_e action = code->codepoints[frame->code_index].action;
    union fus_codepoint_u *args = &code->codepoints[frame->code_index + 1];
    frame->code_index += 1 + state->action_infos[action].n_args;
    RET_IF_NZ(fus_state_action(state, action, args));
    return 0;
}


/*************
 * STACK OPS *
 *************/

int fus_state_dup(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_DUP, NULL);
}
int fus_state_drop(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_DROP, NULL);
}
int fus_state_swap(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_SWAP, NULL);
}
int fus_state_nip(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_NIP, NULL);
}
int fus_state_tuck(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_TUCK, NULL);
}
int fus_state_over(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_OVER, NULL);
}

/*****************
 * VAR/UPVAL OPS *
 *****************/

int fus_state_vars_resize(struct fus_state_t *state, int n_vars){
    if(state->n_frames <= 0){
        fprintf(stderr, "%s: state has no frames\n", __func__);
        return 2;
    }
    struct fus_frame_t *frame = &state->frames[state->n_frames - 1];
    if(fus_state_stack_resize(&frame->var_env, n_vars)){
        fus_state_error(state, __func__, "Could not resize var_env");
        return 1;
    }
    return 0;
}

int fus_state_getvar(struct fus_state_t *state, int i){
    union fus_codepoint_u args[1]; args[0].arg = i;
    return fus_state_action(state, FUS_ACTION_GETVAR, args);
}
int fus_state_setvar(struct fus_state_t *state, int i){
    union fus_codepoint_u args[1]; args[0].arg = i;
    return fus_state_action(state, FUS_ACTION_SETVAR, args);
}



/*****
 * T *
 *****/

/* I don't think we need the whole state->error mechanism!..
   We're going to try to do everything via FUS code instead of
   having a billion utility functions.
   But to make it testable, we'll therefore want to return 1
   on memory error, 2 on stack size error, etc -- so we can
   test for specific errors. */

#define DEFINE_STATE_FUNCTIONS(FUS_T, fus_t, t_uu, uu) \
    \
    int fus_state_push_##fus_t(struct fus_state_t *state, t_uu uu){ \
        union fus_codepoint_u args[1]; args[0].arg = uu; \
        return fus_state_action(state, FUS_ACTION_MK##FUS_T, args); \
    } \
    \
    int fus_state_pop_##fus_t(struct fus_state_t *state, t_uu *uu){ \
        if(state->n_frames <= 0){ \
            fprintf(stderr, "Cannot pop " #fus_t " from state with no frames\n"); \
            return 4; \
        } \
        struct fus_frame_t *frame = &state->frames[state->n_frames - 1]; \
        if(frame->stack.n_values <= 0){ \
            fprintf(stderr, "Cannot pop " #fus_t " from empty stack\n"); \
            return 2; \
        } \
        struct fus_value_t value = frame->stack.values[frame->stack.n_values - 1]; \
        if(value.type != FUS_TYPE_##FUS_T){ \
            fprintf(stderr, "Popped a non-" #fus_t " value [%c]\n", fus_type_to_c(value.type)); \
            return 3; \
        } \
        \
        RET_IF_NZ(fus_state_action(state, FUS_ACTION_DROP, NULL)); \
        *uu = value.u.uu; \
        return 0; \
    } \
    \
    int fus_state_is_##fus_t(struct fus_state_t *state){ \
        return fus_state_action(state, FUS_ACTION_IS##FUS_T, NULL); \
    } \




DEFINE_STATE_FUNCTIONS(VOID, void, int, v)
DEFINE_STATE_FUNCTIONS(BOOL, bool, bool, b)
DEFINE_STATE_FUNCTIONS(INT, int, int, i)
DEFINE_STATE_FUNCTIONS(SYM, sym, int, y)


/*******
 * ARR *
 *******/

int fus_state_arr_len(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_ARR_LEN, NULL);
}
int fus_state_arr_push_l(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_ARR_PUSH_L, NULL);
}
int fus_state_arr_pop_l(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_ARR_POP_L, NULL);
}
int fus_state_arr_push_r(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_ARR_PUSH_R, NULL);
}
int fus_state_arr_pop_r(struct fus_state_t *state){
    return fus_state_action(state, FUS_ACTION_ARR_POP_R, NULL);
}
