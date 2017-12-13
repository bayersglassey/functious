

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

        printf("~ CODE: ");
        fus_fun_code_repr(stdout, runtime->action_infos, runtime->nametable, fus_runtime_frame_get_code(runtime->frame), "{", "}", 0, 0, true);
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

int fus_runtime_push_frame_detailed(struct fus_runtime_t *runtime,
    struct fus_arr_t *callstack, struct fus_arr_t *stack, struct fus_arr_t *vars
){
    struct fus_runtime_frame_t *new_frame = malloc(sizeof(*new_frame));
    if(new_frame == NULL)return 1;

    new_frame->parent = runtime->frame;

    new_frame->callstack = callstack;
    new_frame->stack = stack;
    new_frame->vars = vars;

    fus_arr_attach(new_frame->callstack, 1);
    fus_arr_attach(new_frame->stack, 1);
    fus_arr_attach(new_frame->vars, 1);

    runtime->frame = new_frame;
    // debug_print(runtime, "FRAME START", false);
    return 0;
}

int fus_runtime_push_frame(struct fus_runtime_t *runtime, struct fus_arr_t *code){
    struct fus_arr_t *codestack = fus_arr_create(1);
    if(codestack == NULL)return 1;
    fus_arr_set(codestack, 0, fus_value_arr(code));
    return fus_runtime_push_frame_detailed(runtime, codestack, NULL, NULL);
}

int fus_runtime_pop_frame(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;

    runtime->frame = frame->parent;

    fus_arr_detach(frame->callstack, 1, true);
    fus_arr_detach(frame->stack, 1, true);
    fus_arr_detach(frame->vars, 1, true);
    free(frame);

    // debug_print(runtime, "FRAME END", false);
    return 0;
}




int fus_runtime_push_code(struct fus_runtime_t *runtime, struct fus_arr_t *code){
    // debug_print(runtime, "CALL START", false);
    RET_IF_NZ(fus_arr_push_l(runtime->frame->callstack, fus_value_arr(code)));
    return 0;
}

int fus_runtime_pop_code(struct fus_runtime_t *runtime){
    RET_IF_NZ(fus_arr_pop_l(runtime->frame->callstack, NULL));
    // debug_print(runtime, "CALL END", false);
    return 0;
}

struct fus_arr_t *fus_runtime_frame_get_code(struct fus_runtime_frame_t *frame){
    return fus_arr_get_first(frame->callstack).u.a;
}




int fus_runtime_step(struct fus_runtime_t *runtime){

    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *stack = frame->stack;
    struct fus_arr_t *code = fus_runtime_frame_get_code(frame);

    struct fus_value_t ins[FUS_MAX_ACTION_INS];
    struct fus_value_t *outs;

    int action = fus_arr_get_first(code).u.i;
    struct fus_action_info_t *action_info = &runtime->action_infos[action];
    struct fus_value_t *args = fus_arr_get_ptr(code, 1);

    int signature_in_len = action_info->signature_in_len;
    const char *signature_in = action_info->signature_in;
    int signature_out_len = action_info->signature_out_len;
    const char *signature_out = action_info->signature_out;

    if(runtime->debug_print_step){printf("~ ACTION: "); fus_action_info_print(stdout, action_info); printf("\n");}

    /* Make sure stack has correct signature */
    {
        bool match = fus_arr_match_signature(stack, signature_in_len, signature_in, true);
        if(!match){
            fprintf(stderr, "%s: %i: Stack signature mismatch during %s. ", __func__, __LINE__, action_info->name);
            fprintf(stderr, "Expected: [%s] Found: [", signature_in);
            fus_arr_print_signature(stderr, stack);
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

    /* Pop the "args" (including the action's FUS_TYPE_INT value, which is arg 0) */
    {
        if(runtime->debug_print_step){printf("~ DETACHING ARGS\n");}
        RET_IF_NZ(fus_arr_pop_l_many(code, NULL, action_info->n_args + 1));
    }

    return 0;
}

bool fus_runtime_is_running(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *code = fus_runtime_frame_get_code(frame);
    int code_len = fus_arr_len(code);
    if(code_len == 0)return frame->parent != NULL;

    int n_possible_args = code_len - 1;
    int action = fus_arr_get_first(code).u.i;
    struct fus_action_info_t *action_info = &runtime->action_infos[action];
    if(n_possible_args < action_info->n_args)return false;

    return true;
}

int fus_runtime_run(struct fus_runtime_t *runtime){
    struct fus_runtime_frame_t *frame = runtime->frame;
    struct fus_arr_t *code = fus_runtime_frame_get_code(frame);
    int code_len = fus_arr_len(code);

    /*
    printf("RUNNING CODE: ");
    for(int i = 0; i < code_len; i++){
        fus_value_repr(stdout, runtime->action_infos, runtime->nametable, fus_arr_get(code, i), 0, 0, true);
        printf(" ");
    }
    printf("\n");
    */

    while(1){
        struct fus_runtime_frame_t *frame = runtime->frame;
        struct fus_arr_t *code = fus_runtime_frame_get_code(frame);
        int code_len = fus_arr_len(code);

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

        if(code_len == 0){
            if(fus_arr_len(frame->callstack) > 0){
                RET_IF_NZ(fus_runtime_pop_code(runtime));
                if(runtime->debug_print_step){printf("~ RETURN FROM BLOCK\n");}
            }else{
                if(frame->parent == NULL){
                    /* This is the topmost frame; if it's out of actions, stop execution */
                    if(runtime->debug_print_step){printf("~ RETURN FROM GLOBAL\n");}
                    break;
                }

                if(fus_arr_len(frame->stack) == 0){
                    fprintf(stderr, "%s: %i: frame->stack is empty", __func__, __LINE__);
                    return 2;
                }

                /* pass a value up to parent frame */
                struct fus_arr_t *stack_from = frame->stack;
                struct fus_arr_t *stack_to = frame->parent->stack;
                struct fus_value_t value = fus_arr_get_last(stack_from);
                RET_IF_NZ(fus_arr_push_r(stack_to, value));
                RET_IF_NZ(fus_arr_pop_r(stack_from, NULL));

                RET_IF_NZ(fus_runtime_pop_frame(runtime));
                if(runtime->debug_print_step){printf("~ RETURN FROM FRAME\n");}
            }
        }else if(code_len < 0){
            fprintf(stderr, "%s: %i: code_len %i is < 0", __func__, __LINE__, code_len);
            return 2;
        }else{
            /* Make sure there are enough args for the next action before executing it */
            int n_possible_args = code_len - 1;
            int action = fus_arr_get_first(code).u.i;
            struct fus_action_info_t *action_info = &runtime->action_infos[action];
            if(n_possible_args < action_info->n_args)break;

            RET_IF_NZ(fus_runtime_step(runtime));
        }

        debug_print(runtime, "STEP END", false);
    }

    return 0;
}
