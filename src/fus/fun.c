
#include <stdio.h>
#include <stdlib.h>

#include "util/util.h"
#include "fus/nametable.h"
#include "fus/action.h"
#include "fus/value.h"
#include "fus/fun.h"


/*
I think we want the types (arr labels) to be different for:
The various function-like things can be classified based on this table:
                   expects an arg | can continue
    - processes:      N                 N
    - functions:      Y                 N
    - iterators:      N                 Y
    - coroutines:     Y                 Y
...and somehow disallow e.g. %yield when "can continue" is N.
Or just use %return, but have it be interpreted differently depending on
value of "can continue". --YES
So, we might as well provide both %yield and %return, but have their
behaviour be the same, and it just lets us do a compile-time check based
on their label.
So we need %fun(...), %iter(...), %proc(...), %corot(...) ?..
Or should there be a FUN_FIELD_TYPE, and then:
    FUN_TYPE_FUN
    FUN_TYPE_ITER
    FUN_TYPE_PROC
    FUN_TYPE_COROT
...?
*/


const int stack_indent = 2;
const int stack_max_depth = -1;
const int code_indent = 0;
const int code_max_depth = 0;



struct fus_arr_t *create_fun(struct fus_arr_t *code){
    struct fus_arr_t *fun = fus_arr_create(FUN_FIELDS);
    if(fun == NULL)return NULL;

    struct fus_value_t *fields = fus_arr_get_ptr(fun, 0);

    fields[FUN_FIELD_STACK] = fus_value_arr(fus_arr_create(0));
    fields[FUN_FIELD_STACK_INDEX] = fus_value_int(0);
    fields[FUN_FIELD_CODE] = fus_value_arr(code);
    fields[FUN_FIELD_CODE_INDEX] = fus_value_int(0);

    return fun;
}



int step(struct fus_arr_t *fun, struct fus_nametable_t *nametable){
    /* This function will modify the 'fun' arr, so be sure to pass
    it one which has been "made unique" via mkunique, if necessary. */


    /**************************************************************************
        Set up variables
    **************************************************************************/

    struct fus_value_t *fields = fus_arr_get_ptr(fun, 0);

    struct fus_arr_t *stack = fields[FUN_FIELD_STACK].u.a;
    int stack_index = fields[FUN_FIELD_STACK_INDEX].u.i;
    struct fus_arr_t *code = fields[FUN_FIELD_CODE].u.a;
    int code_index = fields[FUN_FIELD_CODE_INDEX].u.i;

    int stack_len = fus_arr_len(stack);
    int code_len = fus_arr_len(code);
    int local_stack_len = stack_len - stack_index;

    printf("\n");
    printf("s %i/%i, %i: ", stack_index, stack_len, local_stack_len);
        fus_value_repr_maxdepth(stdout, fus_value_arr(stack), nametable, stack_indent, stack_max_depth); printf("\n");
    printf("c %i/%i: ", code_index, code_len);
        fus_value_repr_maxdepth(stdout, fus_value_arr(code), nametable, code_indent, code_max_depth); printf("\n");


    /**************************************************************************
        Local returns
    **************************************************************************/

    if(code_index >= code_len){
        if(stack_index > 0){
            int new_stack_len = stack_index - FUN_FRAME_FIELDS;
            struct fus_value_t *frame_fields = fus_arr_get_ptr(stack, new_stack_len);

            stack_index = frame_fields[FUN_FRAME_FIELD_STACK_INDEX].u.i;
            code = frame_fields[FUN_FRAME_FIELD_CODE].u.a;
            code_index = frame_fields[FUN_FRAME_FIELD_CODE_INDEX].u.i;

            fields[FUN_FIELD_STACK_INDEX].u.i = stack_index;
            fields[FUN_FIELD_CODE].u.a = code;
            fields[FUN_FIELD_CODE_INDEX].u.i = code_index;

            fus_arr_resize(stack, new_stack_len, false /* should be true! */);

            printf("<-\n");
            return 0;
        }else{
            printf("OK\n");
            return 3;
        }
    }


    /**************************************************************************
        Get action
    **************************************************************************/

    struct fus_value_t *action_values = fus_arr_get_ptr(code, code_index);
    struct fus_value_t action_value = action_values[0];

    if(action_value.type != FUS_TYPE_BUILTIN){
        ERR_INFO();
        fprintf(stderr, "@ %i: Expected type 'n', got '%c'\n", code_index, fus_type_to_c(action_value.type));
        return 2;
    }

    enum fus_builtin_e action = action_value.u.n;
    printf("a=%s\n", fus_builtin_get_name(action));

    code_index++;
    fields[FUN_FIELD_CODE_INDEX].u.i = code_index;


    /**************************************************************************
        Execute action
    **************************************************************************/

    switch(action){
        case FUS_BUILTIN_LIT: {
            struct fus_value_t lit_value = action_values[1];
            fus_arr_push_r(stack, lit_value);

            code_index++;
            fields[FUN_FIELD_CODE_INDEX].u.i = code_index;
            break;
        }
        case FUS_BUILTIN_CALL: {
            code_index++;
            struct fus_value_t call_value = action_values[1];
            if(!fus_value_is_arr(call_value, FUS_BUILTIN_CODE)){
                ERR_INFO();
                fprintf(stderr, "@ %i: Expected code\n", code_index);
                return 2;
            }
            struct fus_arr_t *call_code = call_value.u.a;

            fus_arr_resize(stack, stack_len + FUN_FRAME_FIELDS, true);
            struct fus_value_t *frame_fields = fus_arr_get_ptr(stack, stack_index + local_stack_len);

            frame_fields[FUN_FRAME_FIELD_STACK_INDEX] = fus_value_int(stack_index);
            frame_fields[FUN_FRAME_FIELD_CODE] = fus_value_arr(code);
            frame_fields[FUN_FRAME_FIELD_CODE_INDEX] = fus_value_int(code_index);

            stack_index += local_stack_len + FUN_FRAME_FIELDS;
            code = call_code;
            code_index = 0;

            fields[FUN_FIELD_STACK_INDEX].u.i = stack_index;
            fields[FUN_FIELD_CODE].u.a = code;
            fields[FUN_FIELD_CODE_INDEX].u.i = code_index;

            printf("->\n");
            break;
        }
        default: {
            ERR_INFO();
            fprintf(stderr, "@ %i: Unrecognized action: %s\n", code_index, fus_builtin_get_name(action));
            return 2;
        }
    }

    return 0;
}

