
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "action.h"
#include "runtime.h"
#include "value.h"
#include "arr.h"
#include "str.h"
#include "util/util.h"
#include "util/string_utils.h"


struct fus_action_info_t global_action_infos[FUS_ACTIONS];
bool global_action_infos_initialized = false;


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

void fus_action_info_print(FILE *f, struct fus_action_info_t *action_info){
    // if(strlen(action_info->token) > 0)fprintf(f, "%s ", action_info->token);
    fprintf(f, "%s", action_info->name);
    fprintf(f, " [%s] -> [%s]", action_info->signature_in, action_info->signature_out);
}



int fus_action_callback_literal(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0] = args[0]; fus_value_attach(outs[0], 1); return 0;
}
int fus_action_callback_mklambda(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *code = args[0].u.a;
    struct fus_arr_t *callstack = fus_arr_create(1);
    if(callstack == NULL)return 1;

    fus_arr_set(callstack, 0, fus_value_arr(code));

    struct fus_arr_t *f = fus_arr_create(3);
    if(f == NULL)return 1;

    fus_arr_set(f, 0, fus_value_arr(callstack));
    fus_arr_set(f, 1, fus_value_arr(NULL));
    fus_arr_set(f, 2, fus_value_arr(NULL));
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

int fus_action_callback_is_err(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = fus_value_is_err(ins[0]); return 0;
}

int fus_action_callback_getvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_obj_get_sym(runtime->frame->vars, NULL, args[0].u.y, &outs[0]));
    return 0;
}
int fus_action_callback_setvar(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_obj_set_sym(runtime->frame->vars, NULL, args[0].u.y, ins[0]));
    return 0;
}

int fus_action_callback_apply(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *f = ins[0].u.a;

    struct fus_arr_t *callstack = fus_arr_get(f, 0).u.a;
    struct fus_arr_t *stack = fus_arr_get(f, 1).u.a;
    struct fus_arr_t *vars = fus_arr_get(f, 2).u.a;

    RET_IF_NZ(fus_runtime_push_frame_detailed(runtime, callstack, stack, vars));
    RET_IF_NZ(fus_arr_push_r(stack, ins[1]));
    return 0;
}
int fus_action_callback_return(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    ERR_INFO(); fprintf(stderr, "IMPLEMENT PLZ\n");
    return 2;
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
int fus_action_callback_bool_eq(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.b == ins[1].u.b; return 0;
}

/* sym ops */
int fus_action_callback_sym_eq(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.b = ins[0].u.y == ins[1].u.y; return 0;
}

/* arr ops */
int fus_action_callback_arr_len(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = fus_arr_len(ins[0].u.a); return 0;
}
int fus_action_callback_arr_push_l(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_mkunique(&outs[0].u.a));
    return fus_arr_push_l(outs[0].u.a, ins[1]);
}
int fus_action_callback_arr_pop_l (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[0].u.a) == 0){
        outs[0] = outs[1] = fus_value_builtin(FUS_BUILTIN_ERR_EMPTY);
        return 0;
    };
    RET_IF_NZ(fus_arr_mkunique(&outs[0].u.a));
    return fus_arr_pop_l(outs[0].u.a, &outs[1]);
}
int fus_action_callback_arr_push_r(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_mkunique(&outs[0].u.a));
    return fus_arr_push_r(outs[0].u.a, ins[1]);
}
int fus_action_callback_arr_pop_r (struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(fus_arr_len(outs[0].u.a) == 0){
        outs[0] = outs[1] = fus_value_builtin(FUS_BUILTIN_ERR_EMPTY);
        return 0;
    };
    RET_IF_NZ(fus_arr_mkunique(&outs[0].u.a));
    return fus_arr_pop_r(outs[0].u.a, &outs[1]);
}

/* str ops */
int fus_action_callback_str_len(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    outs[0].u.i = fus_str_len(ins[0].u.s); return 0;
}
int fus_action_callback_str_concat(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    struct fus_arr_t *a = ins[0].u.a;
    int a_len = fus_arr_len(a);
    int total_len = 0;
    for(int i = 0; i < a_len; i++){
        struct fus_value_t value = fus_arr_get(a, i);
        if(value.type != FUS_TYPE_STR){
            ERR_INFO(); fprintf(stderr, "Expected type [s], got [%c]\n", fus_type_to_c(value.type));
            return 2;
        }
        total_len += fus_str_len(value.u.s);
    }
    if(total_len > 0){
        char *new_s = malloc(total_len + 1);
        if(new_s == NULL)return 1;

        int j = 0;
        for(int i = 0; i < a_len; i++){
            struct fus_str_t *s = fus_arr_get(a, i).u.s;
            if(s == NULL || s->s == NULL)continue;
            strcpy(new_s + j, s->s);
            j += fus_str_len(s);
        }

        struct fus_str_t *new_ss = fus_str_create(new_s, false);
        if(new_ss == NULL)return 1;
        fus_str_attach(new_ss, 1);
        outs[0].u.s = new_ss;
    }
    return 0;
}

/* obj ops */
int fus_action_callback_obj_get(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int e = fus_obj_get_sym(ins[0].u.a, NULL, args[0].u.y, &outs[0]);
    if(e == 1)return 1;
    if(e == 2)outs[0] = fus_value_builtin(FUS_BUILTIN_ERR_EMPTY);
    return 0;
}
int fus_action_callback_obj_set(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    RET_IF_NZ(fus_arr_mkunique(&outs[0].u.a));
    return fus_obj_set_sym(outs[0].u.a, NULL, args[0].u.y, ins[1]);
}

/* debug ops */
int fus_action_callback_print(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    fus_value_repr(stdout, ins[0], runtime->nametable, 2); printf("\n");
    return 0;
}
int fus_action_callback_print_stack(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    int stack_len = fus_arr_len(runtime->frame->stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(runtime->frame->stack, i);
        fus_value_repr(stdout, value, runtime->nametable, 2); printf("\n");
    }
    return 0;
}
int fus_action_callback_assert(struct fus_runtime_t *runtime, struct fus_value_t ins[], struct fus_value_t outs[], struct fus_value_t *args){
    if(!ins[0].u.b){
        ERR_INFO(); fprintf(stderr, "Failed assertion\n");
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

    #define FUS_ACTION_INFO_INIT(NAME, name, token, sym_suffixed, signature_in, signature_out, n_args, callback) \
        fus_action_info_init(&action_infos[FUS_ACTION_##NAME], name, token, sym_suffixed, \
        signature_in, signature_out, n_args, callback); \

    FUS_ACTION_INFO_INIT(NONE, "none", "", false, "", "", 0, NULL)

    FUS_ACTION_INFO_INIT(LITERAL, "lit", "", false, "", "*", 1, &fus_action_callback_literal)
    FUS_ACTION_INFO_INIT(MKLAMBDA, "mklambda", "", false, "", "f", 1, &fus_action_callback_mklambda)
    FUS_ACTION_INFO_INIT(MKARR, "mkarr", "", false, "", "", 1, &fus_action_callback_mkarr)
    FUS_ACTION_INFO_INIT(MKOBJ, "mkobj", "$", false, "", "o", 0, NULL)
    FUS_ACTION_INFO_INIT(MKERR, "mkerr", "%err", false, "", "e", 0, NULL)
    FUS_ACTION_INFO_INIT(IF, "if", "", false, "b", "", 2, &fus_action_callback_if)
    FUS_ACTION_INFO_INIT(CALL, "call", "", false, "", "", 1, &fus_action_callback_call)
    FUS_ACTION_INFO_INIT(MKARR_CALL, "mkarr_call", "", false, "", "", 1, &fus_action_callback_call)

    FUS_ACTION_INFO_INIT(IS_ERR , "is_err", "", false, "*", "b", 0, &fus_action_callback_is_err)

    FUS_ACTION_INFO_INIT(GETVAR, "get", "", true, "", "*", 1, &fus_action_callback_getvar)
    FUS_ACTION_INFO_INIT(SETVAR, "set", "=", true, "*", "", 1, &fus_action_callback_setvar)

    FUS_ACTION_INFO_INIT(DUP, "dup", "", false, "*", "00", 0, NULL)
    FUS_ACTION_INFO_INIT(DROP, "drop", "", false, "*", "", 0, NULL)
    FUS_ACTION_INFO_INIT(SWAP, "swap", "", false, "**", "10", 0, NULL)
    FUS_ACTION_INFO_INIT(NIP, "nip", "", false, "**", "1", 0, NULL)
    FUS_ACTION_INFO_INIT(TUCK, "tuck", "", false, "**", "101", 0, NULL)
    FUS_ACTION_INFO_INIT(OVER, "over", "", false, "**", "010", 0, NULL)

    FUS_ACTION_INFO_INIT(APPLY, "apply", "@", false, "f*", "*", 0, &fus_action_callback_apply)
    FUS_ACTION_INFO_INIT(RETURN, "ret", "", false, "", "", 0, &fus_action_callback_return)
    FUS_ACTION_INFO_INIT(SYSCALL, "syscall", "%call", false, "*", "", 0, NULL)

    FUS_ACTION_INFO_INIT(POS, "pos", "+", false, "i", "0", 0, &fus_action_callback_pos)
    FUS_ACTION_INFO_INIT(NEG, "neg", "-", false, "i", "0", 0, &fus_action_callback_neg)
    FUS_ACTION_INFO_INIT(ADD, "add", "++", false, "ii", "0", 0, &fus_action_callback_add)
    FUS_ACTION_INFO_INIT(SUB, "sub", "--", false, "ii", "0", 0, &fus_action_callback_sub)
    FUS_ACTION_INFO_INIT(MUL, "mul", "**", false, "ii", "0", 0, &fus_action_callback_mul)
    FUS_ACTION_INFO_INIT(DIV, "div", "//", false, "ii", "0", 0, &fus_action_callback_div)
    FUS_ACTION_INFO_INIT(MOD, "mod", "%%", false, "ii", "0", 0, &fus_action_callback_mod)
    FUS_ACTION_INFO_INIT(POW, "pow", "^^", false, "ii", "0", 0, &fus_action_callback_pow)

    FUS_ACTION_INFO_INIT(EQ, "eq", "==", false, "ii", "b", 0, &fus_action_callback_eq)
    FUS_ACTION_INFO_INIT(NE, "ne", "!=", false, "ii", "b", 0, &fus_action_callback_ne)
    FUS_ACTION_INFO_INIT(LT, "lt", "<" , false, "ii", "b", 0, &fus_action_callback_lt)
    FUS_ACTION_INFO_INIT(LE, "le", "<=", false, "ii", "b", 0, &fus_action_callback_le)
    FUS_ACTION_INFO_INIT(GT, "gt", ">" , false, "ii", "b", 0, &fus_action_callback_gt)
    FUS_ACTION_INFO_INIT(GE, "ge", ">=", false, "ii", "b", 0, &fus_action_callback_ge)

    FUS_ACTION_INFO_INIT(NOT, "not", "!", false, "b", "0", 0, &fus_action_callback_not)
    FUS_ACTION_INFO_INIT(AND, "and", "&&", false, "bb", "0", 0, &fus_action_callback_and)
    FUS_ACTION_INFO_INIT(OR , "or", "||", false, "bb", "0", 0, &fus_action_callback_or )
    FUS_ACTION_INFO_INIT(BOOL_EQ, "bool_eq", "%bool.eq", false, "bb", "0", 0, &fus_action_callback_bool_eq)

    FUS_ACTION_INFO_INIT(SYM_EQ, "sym_eq", "%sym.eq", false, "yy", "b", 0, &fus_action_callback_sym_eq)

    FUS_ACTION_INFO_INIT(ARR_LEN, "arr_len", "%len", false, "a", "i", 0, &fus_action_callback_arr_len)
    FUS_ACTION_INFO_INIT(ARR_PUSH_L, "arr_push_l", "=<<", false, "a*", "0", 0, &fus_action_callback_arr_push_l)
    FUS_ACTION_INFO_INIT(ARR_POP_L,  "arr_pop_l",  "<<",  false, "a", "0*", 0, &fus_action_callback_arr_pop_l )
    FUS_ACTION_INFO_INIT(ARR_PUSH_R, "arr_push_r", "=>>", false, "a*", "0", 0, &fus_action_callback_arr_push_r)
    FUS_ACTION_INFO_INIT(ARR_POP_R,  "arr_pop_r",  ">>", false, "a", "0*", 0, &fus_action_callback_arr_pop_r )

    FUS_ACTION_INFO_INIT(STR_LEN, "str_len", "%str.len", false, "s", "i", 0, &fus_action_callback_str_len)
    FUS_ACTION_INFO_INIT(STR_CONCAT, "str_concat", "%str.concat", false, "a", "s", 0, &fus_action_callback_str_concat)

    FUS_ACTION_INFO_INIT(OBJ_GET, "obj_get", ".", true, "o", "*", 1, &fus_action_callback_obj_get)
    FUS_ACTION_INFO_INIT(OBJ_SET, "obj_set", "=.", true, "o*", "0", 1, &fus_action_callback_obj_set)

    FUS_ACTION_INFO_INIT(PRINT, "print", "", false, "*", "", 0, &fus_action_callback_print)
    FUS_ACTION_INFO_INIT(PRINT_STACK, "printstack", "", false, "", "", 0, &fus_action_callback_print_stack)
    FUS_ACTION_INFO_INIT(ASSERT, "assert", "", false, "b", "", 0, &fus_action_callback_assert)
    FUS_ACTION_INFO_INIT(BREAKPOINT, "breakpoint", "", false, "", "", 0, &fus_action_callback_breakpoint)
}

struct fus_action_info_t *fus_action_get_infos(){
    if(!global_action_infos_initialized){
        fus_action_infos_init(global_action_infos);
    }
    return global_action_infos;
}

struct fus_action_info_t *fus_action_get_info(enum fus_action_e x){
    struct fus_action_info_t *action_infos = fus_action_get_infos();
    if(x < 0 || x >= FUS_ACTIONS){
        ERR_INFO(); fprintf(stderr, "Got unexpected action index %i\n", x);
        return NULL;
    }
    return &action_infos[x];
}

int fus_action_find(const char *s, int s_len){
    struct fus_action_info_t *action_infos = fus_action_get_infos();
    for(int i = 0; i < FUS_ACTIONS; i++){
        struct fus_action_info_t *action_info = &action_infos[i];
        int action_info_name_len = strlen(action_info->name);
        if(
            s_len == action_info_name_len &&
            strncmp(s, action_info->name, action_info_name_len) == 0
        ){
            return i;
        }
    }
    return -1;
}

const char *fus_action_get_name(enum fus_action_e x){
    struct fus_action_info_t *action_info = fus_action_get_info(x);
    if(action_info == NULL)return "<ACTION NOT FOUND>";
    return action_info->name;
}
