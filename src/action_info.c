
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "action_info.h"
#include "runtime.h"
#include "value.h"
#include "arr.h"
#include "str.h"
#include "util/util.h"
#include "util/string_utils.h"


void fus_action_info_init(struct fus_action_info_t *action_info,
    const char *name, const char *token, bool sym_suffixed,
    const char *signature_in, const char *signature_out,
    int n_args, fus_action_callback_f *callback
){
    action_info->name = name;
    action_info->token = token;
    action_info->sym_suffixed = sym_suffixed;
    action_info->signature_in_len = signature_in == NULL? 0: strlen(signature_in);
    action_info->signature_in = signature_in;
    action_info->signature_out_len = signature_out == NULL? 0: strlen(signature_out);
    action_info->signature_out = signature_out;
    action_info->n_args = n_args;
    action_info->callback = callback;
}

void fus_action_info_cleanup(struct fus_action_info_t *action_info){
}

void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info){
    // if(strlen(action_info->token) > 0)fprintf(f, "%s ", action_info->token);
    fprintf(f, "%s", action_info->name);
    fprintf(f, " [%s] -> [%s]", action_info->signature_in, action_info->signature_out);
}



int fus_action_callback_literal(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0] = args[0]; fus_value_attach(outs[0], 1); return 0;
}
int fus_action_callback_mklambda(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *template_upvals = args[0].u.a;
    int n_template_vars = args[1].u.i;
    struct fus_arr_t *code = args[2].u.a;

    struct fus_arr_t *f = fus_arr_create(3);
    if(f == NULL)return 1;

    int n_template_upvals = fus_arr_len(template_upvals) / 2;
    struct fus_arr_t *upvals = fus_arr_create(n_template_upvals);
    if(upvals == NULL)return 1;

    for(int j = 0; j < n_template_upvals; j++){
        bool is_upval_upval = fus_arr_get(template_upvals, j * 2).u.b;
        int i = fus_arr_get(template_upvals, j * 2 + 1).u.i;
        fus_arr_set(upvals, j,
            fus_arr_get((
                is_upval_upval?
                runtime->frame->upvals:
                runtime->frame->vars
            ), i));
    }

    int y_upvals = fus_nametable_get_y(runtime->nametable, "upvals", 6);
    int y_n_vars = fus_nametable_get_y(runtime->nametable, "n_vars", 6);
    int y_code = fus_nametable_get_y(runtime->nametable, "code", 4);

    fus_arr_set(f, 0, fus_value_tagged(y_upvals, fus_value_arr(upvals)));
    fus_arr_set(f, 1, fus_value_tagged(y_n_vars, fus_value_int(n_template_vars)));
    fus_arr_set(f, 2, fus_value_tagged(y_code, fus_value_arr(code)));
    outs[0].u.a = f;
    fus_arr_attach(f, 1);
    return 0;
}
int fus_action_callback_mkarr(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int new_arr_len = args[0].u.i;
    struct fus_arr_t *stack = runtime->frame->stack;
    int stack_len = fus_arr_len(stack);

    struct fus_arr_t *new_arr = fus_arr_create(new_arr_len);
    if(new_arr == NULL)return 1;

    struct fus_value_t *stack_values = fus_arr_get_ptr(stack, stack_len - new_arr_len);
    for(int i = 0; i < new_arr_len; i++){
        new_arr->values[i] = stack_values[i];
        stack_values[i] = fus_value_void();
    }

    RET_IF_NZ(fus_arr_resize(stack, stack_len - new_arr_len + 1, false));
    fus_arr_set(stack, stack_len - new_arr_len, fus_value_arr(new_arr));
    return 0;
}

int fus_action_callback_if(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *code = args[ins[0].u.b? 0: 1].u.a;
    RET_IF_NZ(fus_runtime_push_code(runtime, code));
    return 0;
}
int fus_action_callback_call(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *code = args[0].u.a;
    RET_IF_NZ(fus_runtime_push_code(runtime, code));
    return 0;
}

int fus_action_callback_tag(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(outs[0].tag != FUS_TAG_NONE){
        fprintf(stderr, "%s: %i: Can't overwrite tag\n", __func__, __LINE__);
        return 2;
    }
    outs[0].tag = args[0].u.y;
    return 0;
}

int fus_action_callback_is_void(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_VOID; return 0;
}
int fus_action_callback_is_bool(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_BOOL; return 0;
}
int fus_action_callback_is_int(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_INT; return 0;
}
int fus_action_callback_is_sym(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_SYM; return 0;
}
int fus_action_callback_is_arr(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_ARR; return 0;
}
int fus_action_callback_is_obj(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].type == FUS_TYPE_OBJ; return 0;
}

int fus_action_callback_getvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int i = args[0].u.i;
    int n_vars = fus_arr_len(runtime->frame->vars);
    if(i < 0){
        fprintf(stderr, "Could not get negative var %i\n", i);
        return 2;
    }else if(i >= n_vars){
        fprintf(stderr, "Could not get var %i of array of %i vars\n", i, n_vars);
        return 2;
    }
    outs[0] = fus_arr_get(runtime->frame->vars, i);
    fus_value_attach(outs[0], 1);
    return 0;
}
int fus_action_callback_getupval(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int i = args[0].u.i;
    int n_upvals = fus_arr_len(runtime->frame->upvals);
    if(i < 0){
        fprintf(stderr, "Could not get negative upval %i\n", i);
        return 2;
    }else if(i >= n_upvals){
        fprintf(stderr, "Could not get upval %i of array of %i upvals\n", i, n_upvals);
        return 2;
    }
    outs[0] = fus_arr_get(runtime->frame->upvals, i);
    fus_value_attach(outs[0], 1);
    return 0;
}
int fus_action_callback_setvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int i = args[0].u.i;
    int n_vars = fus_arr_len(runtime->frame->vars);
    if(i < 0){
        fprintf(stderr, "Could not set negative var -%i\n", i);
        return 2;
    }else if(i >= n_vars){
        fprintf(stderr, "Could not set var %i of array of %i vars\n", i, n_vars);
        return 2;
    }
    fus_arr_set(runtime->frame->vars, i, ins[0]);
    return 0;
}

int fus_action_callback_apply(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *f = ins[1].u.a;
    struct fus_arr_t *upvals = fus_arr_get(f, 0).u.a;
    int n_vars = fus_arr_get(f, 1).u.i;
    struct fus_arr_t *code = fus_arr_get(f, 2).u.a;
    RET_IF_NZ(fus_runtime_push_frame(runtime, FUS_RUNTIME_FRAME_TYPE_LAMBDA, upvals, n_vars, code));
    RET_IF_NZ(fus_arr_push_r(runtime->frame->stack, ins[0]));
    RET_IF_NZ(fus_arr_push_r(runtime->frame->stack, ins[1]));
    return 0;
}

/* int ops */
int fus_action_callback_pos(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = ins[0].u.i; return 0;
}
int fus_action_callback_neg(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = -ins[0].u.i; return 0;
}
int fus_action_callback_add(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i += ins[1].u.i; return 0;
}
int fus_action_callback_sub(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i -= ins[1].u.i; return 0;
}
int fus_action_callback_mul(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i *= ins[1].u.i; return 0;
}
int fus_action_callback_div(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = INT_QUO(outs[0].u.i, ins[1].u.i); return 0;
}
int fus_action_callback_mod(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = INT_REM(outs[0].u.i, ins[1].u.i); return 0;
}
int fus_action_callback_pow(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = INT_POW(outs[0].u.i, ins[1].u.i); return 0;
}

/* int -> bool ops */
int fus_action_callback_eq(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i == ins[1].u.i; return 0;
}
int fus_action_callback_ne(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i != ins[1].u.i; return 0;
}
int fus_action_callback_lt(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i <  ins[1].u.i; return 0;
}
int fus_action_callback_le(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i <= ins[1].u.i; return 0;
}
int fus_action_callback_gt(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i >  ins[1].u.i; return 0;
}
int fus_action_callback_ge(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.i >= ins[1].u.i; return 0;
}

/* bool ops */
int fus_action_callback_not(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = !ins[0].u.b; return 0;
}
int fus_action_callback_and(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = outs[0].u.b && ins[1].u.b; return 0;
}
int fus_action_callback_or(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = outs[0].u.b || ins[1].u.b; return 0;
}

/* arr ops */
int fus_action_callback_arr_len(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = fus_arr_len(ins[0].u.a); return 0;
}
int fus_action_callback_arr_push_l(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_alloc(&outs[0].u.a));
    return fus_arr_push_l(outs[0].u.a, ins[1]);
}
int fus_action_callback_arr_pop_l (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[0].u.a) == 0){
        outs[0] = fus_value_void(0);
        outs[1] = fus_value_void(0);
        return 0;
    };
    RET_IF_NZ(fus_arr_alloc(&outs[0].u.a));
    return fus_arr_pop_l(outs[0].u.a, &outs[1]);
}
int fus_action_callback_arr_push_r(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_alloc(&outs[0].u.a));
    return fus_arr_push_r(outs[0].u.a, ins[1]);
}
int fus_action_callback_arr_pop_r (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[0].u.a) == 0){
        outs[0] = fus_value_void(0);
        outs[1] = fus_value_void(0);
        return 0;
    };
    RET_IF_NZ(fus_arr_alloc(&outs[0].u.a));
    return fus_arr_pop_r(outs[0].u.a, &outs[1]);
}

/* str ops */
int fus_action_callback_str_len(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = fus_str_len(ins[0].u.s); return 0;
}

/* obj ops */
int fus_action_callback_obj_get(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    return fus_obj_get_sym(ins[0].u.a, NULL, args[0].u.y, &outs[0]);
}
int fus_action_callback_obj_set(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_alloc(&outs[0].u.a));
    return fus_obj_set_sym(outs[0].u.a, NULL, args[0].u.y, ins[1]);
}

int fus_action_callback_print(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    fus_value_repr(stdout, runtime->action_infos, runtime->nametable, ins[0], 2, 0, true); printf("\n");
    return 0;
}
int fus_action_callback_print_stack(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int stack_len = fus_arr_len(runtime->frame->stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(runtime->frame->stack, i);
        fus_value_repr(stdout, runtime->action_infos, runtime->nametable, value, 2, 0, true); printf("\n");
    }
    return 0;
}
int fus_action_callback_assert(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(!ins[0].u.b){
        fprintf(stderr, "%s: %i: Failed assertion\n", __func__, __LINE__);
        return 2;
    }
    return 0;
}
int fus_action_callback_breakpoint(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    runtime->debug_paused = true;
    return 0;
}

void fus_action_infos_init(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_init(&action_infos[i], NULL, NULL, false, NULL, NULL, 0, NULL);
    }

    #define FUS_ACTION_INFO_INIT(NAME, token, sym_suffixed, signature_in, signature_out, n_args, callback) \
        fus_action_info_init(&action_infos[FUS_ACTION_##NAME], #NAME, token, sym_suffixed, \
        signature_in, signature_out, n_args, callback); \

    /* NOTE: the signatures are 'backwards', that is, TOS is at left.
    That's because C strings are silly and we can't easily iterate over
    them right-to-left. */

    FUS_ACTION_INFO_INIT(NONE, "", false, "", "", 0, NULL)

    FUS_ACTION_INFO_INIT(LITERAL, "", false, "", "*", 1, &fus_action_callback_literal)
    FUS_ACTION_INFO_INIT(MKLAMBDA, "", false, "", "f", 3, &fus_action_callback_mklambda)
    FUS_ACTION_INFO_INIT(MKARR, "", false, "", "", 1, &fus_action_callback_mkarr)
    FUS_ACTION_INFO_INIT(MKOBJ, "$", false, "", "o", 0, NULL)
    FUS_ACTION_INFO_INIT(IF, "", false, "b", "", 2, &fus_action_callback_if)
    FUS_ACTION_INFO_INIT(CALL, "", false, "", "", 1, &fus_action_callback_call)

    FUS_ACTION_INFO_INIT(TAG, ":", true, "*", "0", 1, &fus_action_callback_tag)

    FUS_ACTION_INFO_INIT(IS_VOID, "%is_void", false, "*", "b", 0, &fus_action_callback_is_void)
    FUS_ACTION_INFO_INIT(IS_BOOL, "%is_bool", false, "*", "b", 0, &fus_action_callback_is_bool)
    FUS_ACTION_INFO_INIT(IS_INT , "%is_int", false, "*", "b", 0, &fus_action_callback_is_int )
    FUS_ACTION_INFO_INIT(IS_SYM , "%is_sym", false, "*", "b", 0, &fus_action_callback_is_sym )
    FUS_ACTION_INFO_INIT(IS_ARR , "%is_arr", false, "*", "b", 0, &fus_action_callback_is_arr )
    FUS_ACTION_INFO_INIT(IS_OBJ , "%is_obj", false, "*", "b", 0, &fus_action_callback_is_obj )

    FUS_ACTION_INFO_INIT(GETVAR, "", true, "", "*", 1, &fus_action_callback_getvar)
    FUS_ACTION_INFO_INIT(GETUPVAL, "", true, "", "*", 1, &fus_action_callback_getupval)
    FUS_ACTION_INFO_INIT(SETVAR, "=", true, "*", "", 1, &fus_action_callback_setvar)

    FUS_ACTION_INFO_INIT(DUP, "%dup", false, "*", "00", 0, NULL)
    FUS_ACTION_INFO_INIT(DROP, "%drop", false, "*", "", 0, NULL)
    FUS_ACTION_INFO_INIT(SWAP, "%swap", false, "**", "10", 0, NULL)
    FUS_ACTION_INFO_INIT(NIP, "%nip", false, "**", "1", 0, NULL)
    FUS_ACTION_INFO_INIT(TUCK, "%tuck", false, "**", "101", 0, NULL)
    FUS_ACTION_INFO_INIT(OVER, "%over", false, "**", "010", 0, NULL)

    FUS_ACTION_INFO_INIT(APPLY, "@", false, "*f", "*", 0, &fus_action_callback_apply)

    FUS_ACTION_INFO_INIT(POS, "+", false, "i", "0", 0, &fus_action_callback_pos)
    FUS_ACTION_INFO_INIT(NEG, "-", false, "i", "0", 0, &fus_action_callback_neg)
    FUS_ACTION_INFO_INIT(ADD, "++", false, "ii", "0", 0, &fus_action_callback_add)
    FUS_ACTION_INFO_INIT(SUB, "--", false, "ii", "0", 0, &fus_action_callback_sub)
    FUS_ACTION_INFO_INIT(MUL, "**", false, "ii", "0", 0, &fus_action_callback_mul)
    FUS_ACTION_INFO_INIT(DIV, "//", false, "ii", "0", 0, &fus_action_callback_div)
    FUS_ACTION_INFO_INIT(MOD, "%%", false, "ii", "0", 0, &fus_action_callback_mod)
    FUS_ACTION_INFO_INIT(POW, "^^", false, "ii", "0", 0, &fus_action_callback_pow)

    FUS_ACTION_INFO_INIT(EQ, "==", false, "ii", "b", 0, &fus_action_callback_eq)
    FUS_ACTION_INFO_INIT(NE, "!=", false, "ii", "b", 0, &fus_action_callback_ne)
    FUS_ACTION_INFO_INIT(LT, "<" , false, "ii", "b", 0, &fus_action_callback_lt)
    FUS_ACTION_INFO_INIT(LE, "<=", false, "ii", "b", 0, &fus_action_callback_le)
    FUS_ACTION_INFO_INIT(GT, ">" , false, "ii", "b", 0, &fus_action_callback_gt)
    FUS_ACTION_INFO_INIT(GE, ">=", false, "ii", "b", 0, &fus_action_callback_ge)

    FUS_ACTION_INFO_INIT(NOT, "!", false, "b", "0", 0, &fus_action_callback_not)
    FUS_ACTION_INFO_INIT(AND, "&&", false, "bb", "0", 0, &fus_action_callback_and)
    FUS_ACTION_INFO_INIT(OR , "||", false, "bb", "0", 0, &fus_action_callback_or )

    FUS_ACTION_INFO_INIT(ARR_LEN, "%len", false, "a", "i", 0, &fus_action_callback_arr_len)
    FUS_ACTION_INFO_INIT(ARR_PUSH_L, "=<<", false, "a*", "0", 0, &fus_action_callback_arr_push_l)
    FUS_ACTION_INFO_INIT(ARR_POP_L,   "<<", false, "a", "0*", 0, &fus_action_callback_arr_pop_l )
    FUS_ACTION_INFO_INIT(ARR_PUSH_R, "=>>", false, "a*", "0", 0, &fus_action_callback_arr_push_r)
    FUS_ACTION_INFO_INIT(ARR_POP_R,   ">>", false, "a", "0*", 0, &fus_action_callback_arr_pop_r )

    FUS_ACTION_INFO_INIT(STR_LEN, "%str.len", false, "s", "i", 0, &fus_action_callback_str_len)

    FUS_ACTION_INFO_INIT(OBJ_GET, ".", true, "o", "*", 1, &fus_action_callback_obj_get)
    FUS_ACTION_INFO_INIT(OBJ_SET, "=.", true, "o*", "0", 1, &fus_action_callback_obj_set)

    FUS_ACTION_INFO_INIT(PRINT, "%print", false, "*", "", 0, &fus_action_callback_print)
    FUS_ACTION_INFO_INIT(PRINT_STACK, "%printstack", false, "", "", 0, &fus_action_callback_print_stack)
    FUS_ACTION_INFO_INIT(ASSERT, "%assert", false, "b", "", 0, &fus_action_callback_assert)
    FUS_ACTION_INFO_INIT(BREAKPOINT, "%breakpoint", false, "", "", 0, &fus_action_callback_breakpoint)

    for(int i = 0; i < FUS_ACTIONS; i++){
        // fus_action_info_print(stdout, &action_infos[i]); printf("\n");
    }
}

void fus_action_infos_cleanup(struct fus_action_info_t action_infos[FUS_ACTIONS]){
    for(int i = 0; i < FUS_ACTIONS; i++){
        fus_action_info_cleanup(&action_infos[i]);
    }
}

