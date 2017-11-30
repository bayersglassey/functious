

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
#include "fun.h"
#include "runtime.h"
#include "action_info.h"


#define DEBUG_STEP_DEFAULT false



void debug_print(struct fus_runtime_t *runtime, const char *msg, bool newline){
    if(runtime->debug_print_step){
        if(newline)printf("\n");
        if(msg != NULL)printf("~~~ %s\n", msg);

        printf("~ CODE (%i): ", runtime->frame->code_index);
        fus_fun_code_repr(stdout, runtime->action_infos, runtime->nametable, runtime->frame->code, runtime->frame->code_index, "{", "}", 0, 0, true);
        printf("\n");

        printf("~ STACK: ");
        fus_arr_repr(stdout, runtime->action_infos, runtime->nametable, runtime->frame->stack, 0, 0, true);
        printf("\n");
    }
}



/* MEM MGMT */

struct fus_runtime_t *fus_runtime_create(struct fus_action_info_t *action_infos, struct fus_nametable_t *nametable){
    struct fus_runtime_t *runtime = malloc(sizeof(*runtime));
    if(runtime == NULL)return NULL;

    runtime->action_infos = action_infos;
    runtime->nametable = nametable;
    runtime->frame = NULL;

    runtime->debug_print_step = DEBUG_STEP_DEFAULT;
    runtime->debug_paused = false;

    return runtime;
}

int fus_runtime_push_frame(struct fus_runtime_t *runtime, int type, struct fus_arr_t *upvals, int n_vars, struct fus_arr_t *code){
    struct fus_runtime_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->type = type;
    new_frame->parent = runtime->frame;
    new_frame->vars = fus_arr_create(n_vars);
    new_frame->upvals = upvals;
    new_frame->stack = fus_arr_create(0);
    new_frame->callstack = fus_arr_create(0);
    new_frame->code = code;
    new_frame->code_index = 0;

    if(new_frame->vars == NULL || new_frame->stack == NULL || new_frame->callstack == NULL){
        free(new_frame->vars);
        free(new_frame->stack);
        free(new_frame->callstack);
        free(new_frame);
        return 1;
    }

    fus_arr_attach(new_frame->vars, 1);
    fus_arr_attach(new_frame->upvals, 1);
    fus_arr_attach(new_frame->stack, 1);
    fus_arr_attach(new_frame->callstack, 1);

    runtime->frame = new_frame;
    // debug_print(runtime, "FRAME START", false);
    return 0;
}

int fus_runtime_pop_frame(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;

    if(frame->type == FUS_RUNTIME_FRAME_TYPE_LAMBDA){
        struct fus_arr_t *stack_from = runtime->frame->stack;
        struct fus_arr_t *stack_to = runtime->frame->parent->stack;
        struct fus_value_t value = fus_arr_get(stack_from, fus_arr_len(stack_from) - 1);
        fus_arr_set(stack_to, fus_arr_len(stack_to) - 1, value);
    }

    runtime->frame = frame->parent;

    fus_arr_detach(frame->vars, 1, true);
    fus_arr_detach(frame->upvals, 1, true);
    fus_arr_detach(frame->stack, 1, true);
    fus_arr_detach(frame->callstack, 1, true);
    free(frame);

    // debug_print(runtime, "FRAME END", false);
    return 0;
}

int fus_runtime_push_code(struct fus_runtime_t *runtime, struct fus_arr_t *code){
    // debug_print(runtime, "CALL START", false);
    RET_IF_NZ(fus_arr_push_r(runtime->frame->callstack, fus_value_int(runtime->frame->code_index)));
    RET_IF_NZ(fus_arr_push_r(runtime->frame->callstack, fus_value_arr(runtime->frame->code)));
    runtime->frame->code = code;
    fus_arr_attach(code, 1);
    runtime->frame->code_index = 0;
    return 0;
}

int fus_runtime_pop_code(struct fus_runtime_t *runtime){
    struct fus_value_t value_code;
    struct fus_value_t value_code_index;
    RET_IF_NZ(fus_arr_pop_r(runtime->frame->callstack, &value_code));
    RET_IF_NZ(fus_arr_pop_r(runtime->frame->callstack, &value_code_index));
    runtime->frame->code = value_code.u.a;
    runtime->frame->code_index = value_code_index.u.i;
    // debug_print(runtime, "CALL END", false);
    return 0;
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

    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *stack = frame->stack;
    struct fus_arr_t *vars = frame->vars;
    struct fus_arr_t *upvals = frame->upvals;

    int action = fus_arr_get(frame->code, frame->code_index).u.i;
    struct fus_action_info_t *action_info = &runtime->action_infos[action];
    struct fus_value_t *args = fus_arr_get_ptr(frame->code, frame->code_index + 1);

    int signature_in_len = action_info->signature_in_len;
    const char *signature_in = action_info->signature_in;
    int signature_out_len = action_info->signature_out_len;
    const char *signature_out = action_info->signature_out;

    if(runtime->debug_print_step){printf("~ ACTION: "); fus_action_info_print(stdout, action_info); printf("\n");}

    struct fus_value_t ins[3];
    struct fus_value_t *outs;

    frame->code_index += 1 + action_info->n_args;

    /* Make sure stack has correct signature */
    {
        bool match = match_signature(stack, signature_in_len, signature_in);
        if(!match){
            fprintf(stderr, "%s: %i: Stack signature mismatch during %s. ", __func__, __LINE__, action_info->name);
            fprintf(stderr, "Expected: [%s] Found: [", signature_in);
            print_signature(stderr, stack);
            fprintf(stderr, "]\n");
            return 2;
        }
    }

    /* Copy the "ins" to a local array (to protect them from being overwritten on the stack) */
    {
        if(runtime->debug_print_step){printf("~ COPYING INS:\n");}
        int stack_len = fus_arr_len(stack);
        for(int i = 0; i < signature_in_len; i++){
            struct fus_value_t value = fus_arr_get(stack, stack_len - signature_in_len + i);
            if(runtime->debug_print_step){
                printf("~  %i: ", i); fus_value_repr(stdout, runtime->action_infos, runtime->nametable, value, 0, 0, true); printf("\n");
            }
            ins[i] = value;
        }
    }

    /* Resize frame->stack to whatever it's supposed to be, without doing any detaches... */
    {
        int stack_len = fus_arr_len(stack);
        RET_IF_NZ(fus_arr_resize(stack, stack_len - signature_in_len + signature_out_len, false));
    }

    /* Point the "outs" at the correct place in the stack */
    {
        int stack_len = fus_arr_len(stack);
        outs = fus_arr_get_ptr(stack, stack_len - signature_out_len);
    }

    /* Set up the "outs" according to the signature */
    {
        if(runtime->debug_print_step){printf("~ SETTING OUTS:\n");}
        for(int i = 0; i < signature_out_len; i++){
            char c = signature_out[i];
            struct fus_value_t value;
            if(c >= '0' && c <= '9'){
                int in_i = c - '0';
                value = ins[in_i];
            }else{
                enum fus_type_e type = c == '*'? FUS_TYPE_VOID: fus_type_from_c(c);
                value = fus_value(type);
            }
            if(runtime->debug_print_step){
                printf("~  %c: ", c); fus_value_repr(stdout, runtime->action_infos, runtime->nametable, value, 0, 0, true); printf("\n");
            }
            outs[i] = value;
            fus_value_attach(value, 1);
        }
    }

    /* Call the callback */
    if(action_info->callback != NULL){
        if(runtime->debug_print_step){printf("~ CALLING CALLBACK...\n");}
        RET_IF_NZ((*action_info->callback)(runtime, ins, outs, args))
    }

    /* Detach the "ins" */
    {
        if(runtime->debug_print_step){printf("~ DETACHING INS:\n");}
        for(int i = 0; i < signature_in_len; i++){
            if(runtime->debug_print_step){
                printf("~  %i: ", i); fus_value_repr(stdout, runtime->action_infos, runtime->nametable, ins[i], 0, 0, true); printf("\n");
            }
            fus_value_detach(ins[i], 1, true);
        }
    }

    return 0;
}

bool fus_runtime_is_running(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *code = frame->code;
    int code_len = fus_arr_len(code);
    int code_index = frame->code_index;
    if(code_index == code_len && frame->type == FUS_RUNTIME_FRAME_TYPE_GLOBAL)return false;

    int n_args = code_len - code_index - 1;
    int action = fus_arr_get(code, code_index).u.i;
    struct fus_action_info_t *action_info = &runtime->action_infos[action];
    if(n_args < action_info->n_args)return false;

    return true;
}

int fus_runtime_run(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *code = frame->code;
    int code_len = fus_arr_len(code);
    int code_index = frame->code_index;

    /*
    printf("RUNNING CODE: ");
    for(int i = code_index; i < code_len; i++){
        fus_value_repr(stdout, runtime->action_infos, runtime->nametable, fus_arr_get(code, i), 0, 0, true);
        printf(" ");
    }
    printf("\n");
    */

    while(1){
        struct fus_runtime_frame_t *frame = runtime->frame;
        struct fus_arr_t *code = frame->code;
        int code_len = fus_arr_len(code);
        int code_index = frame->code_index;

        if(runtime->debug_paused){
            printf("Paused... (c)ontinue (n)ext (q)uit: ");
            bool paused = true;
            while(paused){
                char c = getchar();
                switch(c){
                    case 'c': runtime->debug_paused = false; paused = false; break;
                    case 'n': paused = false; break;
                    case 'q': printf("Quitting!\n"); return 2;
                    case '\n': break;
                    default: printf("Invalid option\n"); break;
                }
            }
        }

        debug_print(runtime, "STEP START", true);

        if(code_index == code_len){
            if(fus_arr_len(frame->callstack) > 0){
                RET_IF_NZ(fus_runtime_pop_code(runtime));
                if(runtime->debug_print_step){printf("~ RETURN FROM BLOCK\n");}
            }else{
                if(frame->type == FUS_RUNTIME_FRAME_TYPE_GLOBAL){
                    /* This is the topmost frame; if it's out of actions, stop execution */
                    if(runtime->debug_print_step){printf("~ RETURN FROM GLOBAL\n");}
                    break;
                }
                RET_IF_NZ(fus_runtime_pop_frame(runtime));
                if(runtime->debug_print_step){printf("~ RETURN FROM FRAME\n");}
            }
        }else if(code_index > code_len){
            fprintf(stderr, "%s: %i: code_index %i is past code_len %i", __func__, __LINE__, code_index, code_len);
            return 2;
        }else{
            /* Make sure there are enough args for the next action before executing it */
            int n_args = code_len - code_index - 1;
            int action = fus_arr_get(code, code_index).u.i;
            struct fus_action_info_t *action_info = &runtime->action_infos[action];
            if(n_args < action_info->n_args)break;

            RET_IF_NZ(fus_runtime_step(runtime));
        }

        debug_print(runtime, "STEP END", false);
    }

    return 0;
}
