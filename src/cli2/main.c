
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"
#include "fus/nametable.h"
#include "fus/action.h"
#include "fus/value.h"

struct fus_value_t;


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

enum fus_fun_field_e {
    /* stack index: start of stack space used by current code "frame".
    The "return" data is stored on the stack, directly before the stack index. */
    FUN_FIELD_STACK,
    FUN_FIELD_STACK_INDEX,

    /* code index: index of next action to execute */
    FUN_FIELD_CODE,
    FUN_FIELD_CODE_INDEX,

    FUN_FIELDS
};

enum fus_fun_frame_field_e {
    /* shape of data stored on the stack, used to "return" from local calls */

    FUN_FRAME_FIELD_STACK_INDEX,

    FUN_FRAME_FIELD_CODE,
    FUN_FRAME_FIELD_CODE_INDEX,

    FUN_FRAME_FIELDS
};


int step(struct fus_arr_t *fun){
    /* This function will modify the 'fun' arr, so be sure to pass
    it one which has been "made unique" via mkunique, if necessary. */

    struct fus_value_t *fields = fus_arr_get_ptr(fun, 0);

    struct fus_arr_t *stack = fields[FUN_FIELD_STACK].u.a;
    int stack_index = fields[FUN_FIELD_STACK_INDEX].u.i;
    struct fus_arr_t *code = fields[FUN_FIELD_CODE].u.a;
    int code_index = fields[FUN_FIELD_CODE_INDEX].u.i;

    int stack_len = fus_arr_len(stack);
    int code_len = fus_arr_len(code);

    if(code_index >= code_len){
        /* NEED TO CHECK WHETHER WE CAN DO A "LOCAL RETURN" */
        return 3;
    }

    struct fus_value_t *action_values = fus_arr_get_ptr(code, code_index);
    struct fus_value_t action_value = action_values[0];

    if(action_value.type != FUS_TYPE_BUILTIN){
        ERR_INFO();
        fprintf(stderr, "@ %i: Expected type 'n', got '%c'\n", code_index, fus_type_to_c(action_value.type));
        return 2;
    }

    enum fus_builtin_e action = action_value.u.n;

    code_index++;
    fields[FUN_FIELD_CODE_INDEX].u.i = code_index;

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

            int local_stack_len = stack_len - stack_index;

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


int main(int n_args, char *args[]){
    struct fus_serializer_t *serializer;
    RET_IF_NZ(fus_serializer_argparse(FUS_SERIALIZER_FRAME_TYPE_PAREN, n_args, args, &serializer));

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));

    printf("REPR:\n");
    fus_value_repr(stdout, value, serializer->nametable, 2); printf("\n");

    if(!fus_value_is_arr(value, FUS_BUILTIN_CODE)){
        ERR_INFO();
        fprintf(stderr, "Expected code\n");
        return 2;
    }

    struct fus_arr_t *fun = create_fun(value.u.a);

    int e = 0;
    while(e == 0){
        fus_value_repr(stdout, fus_value_arr(fun), serializer->nametable, 0); printf("\n");
        e = step(fun);
    }
    if(e == 3)printf("RETURNING:\n");
    else printf("EXITING WITH CODE %i:\n", e);
    fus_value_repr(stdout, fus_value_arr(fun), serializer->nametable, 0); printf("\n");

    printf("OK!\n");
    return 0;
}
