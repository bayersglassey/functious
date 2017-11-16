

/*
    An extremely simple runtime which only supports running lambda templates.
    No REPL or anything fancy like that.
*/

#include <stdlib.h>
#include <stdio.h>

#include "util/util.h"
#include "value.h"
#include "arr.h"
#include "obj.h"
#include "runtime.h"
#include "action_info.h"


#define FAKE_RUNTIME_STEP false
#define DEBUG_RUNTIME_ACTION true



/* MEM MGMT */

struct fus_runtime_t *fus_runtime_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;

    runtime->action_infos = action_infos;
    runtime->nametable = nametable;
    runtime->frame = NULL;

    return runtime;
}

int fus_runtime_push_frame(struct fus_runtime_t *runtime, int n_vars, int n_upvals, struct fus_arr_t *code){
    struct fus_runtime_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->parent = runtime->frame;
    new_frame->vars = fus_arr_create(n_vars);
    new_frame->upvals = fus_arr_create(n_upvals);
    new_frame->stack = fus_arr_create(0);
    new_frame->code = code;
    new_frame->code_index = 0;

    if(new_frame->vars == NULL || new_frame->upvals == NULL || new_frame->stack == NULL){
        free(new_frame->vars);
        free(new_frame->upvals);
        free(new_frame->stack);
        free(new_frame);
        return 1;
    }

    runtime->frame = new_frame;
    return 0;
}

void fus_runtime_pop_frame(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *old_frame = runtime->frame;

    fus_arr_cleanup(old_frame->vars);
    fus_arr_cleanup(old_frame->upvals);
    fus_arr_cleanup(old_frame->stack);

    free(old_frame->vars);
    free(old_frame->upvals);
    free(old_frame->stack);
    free(old_frame);

    runtime->frame = old_frame->parent;
}

bool match_signature(struct fus_arr_t *stack, int signature_len, const char *signature){
    /*
        Expects a stack signature, that is, a string whose characters
        represent types.
        The string represents the stack (with TOS at right).
    */
    int stack_len = fus_arr_len(stack);
    if(signature_len > stack_len)return false;
    for(int i = 0; i < signature_len; i++){
        char c = signature[signature_len - 1 - i];
        enum fus_type_e type = fus_type_from_c(c);
        struct fus_value_t value = fus_arr_get(stack, stack_len - 1 - i);
        if(c != '*' && type != value.type)return false;
    }
    return true;
}

void print_signature(FILE *file, struct fus_arr_t *stack){
    int stack_len = fus_arr_len(stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(stack, i);
        fputc(fus_type_to_c(value.type), file);
    }
}




int fus_runtime_step(struct fus_runtime_t *runtime){

    if(FAKE_RUNTIME_STEP){
        runtime->frame->code_index++;
        return 0;
    }

    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *stack = frame->stack;
    struct fus_arr_t *vars = frame->vars;
    struct fus_arr_t *upvals = frame->upvals;

    int action = fus_arr_get(frame->code, frame->code_index).u.i;
    struct fus_action_info_t *action_info = &runtime->action_infos[action];
    struct fus_value_t *args = fus_arr_get_ptr(frame->code, frame->code_index + 1);

    runtime->frame->code_index += 1 + action_info->n_args;

    int signature_in_len = action_info->signature_in_len;
    const char *signature_in = action_info->signature_in;
    int signature_out_len = action_info->signature_out_len;
    const char *signature_out = action_info->signature_out;

    struct fus_value_t ins[3];
    struct fus_value_t outs[3];

    if(DEBUG_RUNTIME_ACTION){
        printf("\n");
        printf("~~~ "); fus_action_info_print(stdout, action_info); printf("\n");
        printf("~ STACK @ START: "); fus_arr_repr(stdout, runtime->nametable, stack, 0, 0, true); printf("\n");
    }

    /* Make sure stack has correct signature */
    {
        bool match = match_signature(stack, signature_in_len, signature_in);
        if(!match){
            fprintf(stderr, "%s: %i: Stack signature mismatch.\n", __func__, __LINE__);
            fprintf(stderr, "Expected: [%s] Found: [", signature_in); print_signature(stderr, stack); fprintf(stderr, "]\n");
            return 2;
        }
    }

    /* Copy the "ins" to a local array */
    {
        for(int i = 0; i < signature_in_len; i++){
            int stack_len = fus_arr_len(stack);
            struct fus_value_t value = fus_arr_get(stack, stack_len - 1 - i);
            ins[i] = value;
            fus_value_attach(value, 1);
        }
    }

    /* Resize frame->stack to whatever it's supposed to be, without doing any detaches... */
    {
        int stack_len = fus_arr_len(stack);
        RET_IF_NZ(fus_arr_resize(stack, stack_len - signature_in_len + signature_out_len));
    }

    /* Set up the "outs" according to the signature */
    {
        if(DEBUG_RUNTIME_ACTION){printf("~ SETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            char c = signature_out[signature_out_len - 1 - i];
            struct fus_value_t value;
            if(c >= '0' && c <= '9'){
                int in_i = c - '0';
                value = ins[in_i];
            }else{
                enum fus_type_e type = c == '*'? FUS_TYPE_VOID: fus_type_from_c(c);
                value = fus_value(type);
            }
            if(DEBUG_RUNTIME_ACTION){printf("~  %c: ", c); fus_value_repr(stdout, runtime->nametable, value, 0, 0, true); printf("\n");}
            outs[i] = value;
            fus_value_attach(value, 1);
        }
    }

    /* Call the callback */
    if(action_info->callback != NULL){
        RET_IF_NZ((*action_info->callback)(runtime, ins, outs, args))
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
        if(DEBUG_RUNTIME_ACTION){printf("~ GETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            if(DEBUG_RUNTIME_ACTION){printf("~  "); fus_value_repr(stdout, runtime->nametable, outs[i], 0, 0, true); printf("\n");}
            int stack_len = fus_arr_len(stack);
            fus_arr_set(stack, stack_len - 1 - i, outs[i]);
        }
    }

    if(DEBUG_RUNTIME_ACTION){printf("~ STACK @ END: "); fus_arr_repr(stdout, runtime->nametable, stack, 0, 0, true); printf("\n");}

    return 0;
}

int fus_runtime_run(struct fus_runtime_t *runtime){
    struct fus_arr_t *code = runtime->frame->code;
    int code_len = fus_arr_len(code);
    int code_index = runtime->frame->code_index;

    printf("RUNNING CODE: ");
    for(int i = code_index; i < code_len; i++){
        fus_value_repr(stdout, runtime->nametable, fus_arr_get(code, i), 0, 0, true);
        printf(" ");
    }
    printf("\n");

    while(runtime->frame->code_index < code_len){
        RET_IF_NZ(fus_runtime_step(runtime));
    }

    return 0;
}
