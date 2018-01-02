
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>

#include "util/util.h"
#include "nametable.h"
#include "action_info.h"
#include "value.h"
#include "walk.h"
#include "str.h"
#include "arr.h"
#include "obj.h"


/* Types & Signatures */

int index_of(const char *s, char c){
    char *s2 = strchr(s, c);
    if(s2 == NULL)return -1;
    return s2 - s;
}

enum fus_type_e fus_type_from_c(char c){
    return index_of(FUS_TYPE_SIGNATURE, c);
}

int fus_type_to_c(enum fus_type_e type){
    if(type < 0 || type >= FUS_TYPES)return '!';
    return FUS_TYPE_SIGNATURE[type];
}


const char *FUS_TYPE_TXT_OPEN[FUS_TYPES] = {
    "", "", "", "",
    "", "[", "'(", "%err(", "$(",
    "{", ""
};
const char *FUS_TYPE_TXT_CLOSE[FUS_TYPES] = {
    "", "", "", "",
    "", "]", ")", ")", ")",
    "}", ""
};



/* creation: */

struct fus_value_t fus_value_str(struct fus_str_t *s){
    struct fus_value_t value;
    value.type = FUS_TYPE_STR;
    value.u.s = s;
    return value;
}

struct fus_value_t fus_value_fun(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_FUN;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_arr(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ARR;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_err(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ERR;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_obj(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_OBJ;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_code(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_CODE;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_bool(bool b){
    struct fus_value_t value;
    value.type = FUS_TYPE_BOOL;
    value.u.b = b;
    return value;
}

struct fus_value_t fus_value_int(int i){
    struct fus_value_t value;
    value.type = FUS_TYPE_INT;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_action(enum fus_action_e i){
    struct fus_value_t value;
    value.type = FUS_TYPE_ACTION;
    value.u.i = i;
    return value;
}

struct fus_value_t fus_value_sym(int y){
    struct fus_value_t value;
    value.type = FUS_TYPE_SYM;
    value.u.y = y;
    return value;
}

struct fus_value_t fus_value_void(){
    struct fus_value_t value;
    value.type = FUS_TYPE_VOID;
    value.u.i = 0;
    return value;
}



/* fus_value_t */

struct fus_value_t fus_value(enum fus_type_e type){
    switch(type){
        case FUS_TYPE_STR: return fus_value_str(NULL);
        case FUS_TYPE_FUN: return fus_value_fun(NULL);
        case FUS_TYPE_OBJ: return fus_value_obj(NULL);
        case FUS_TYPE_ARR: return fus_value_arr(NULL);
        case FUS_TYPE_ERR: return fus_value_err(NULL);
        case FUS_TYPE_CODE: return fus_value_code(NULL);
        case FUS_TYPE_BOOL: return fus_value_bool(false);
        case FUS_TYPE_INT: return fus_value_int(0);
        case FUS_TYPE_ACTION: return fus_value_int(FUS_ACTION_NONE);
        case FUS_TYPE_SYM: return fus_value_sym(0);

        default:
        case FUS_TYPE_VOID: return fus_value_void();
    }
}

struct fus_value_header_t *fus_value_get_header(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_STR:
            return value.u.s != NULL? &value.u.s->header: NULL;
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            return value.u.a != NULL? &value.u.a->header: NULL;
        default:
            return NULL;
    }
}

void fus_value_attach(struct fus_value_t value, int refcount){
    switch(value.type){
        case FUS_TYPE_STR:
            fus_str_attach(value.u.s, refcount); break;
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            fus_arr_attach(value.u.a, refcount); break;
        default:
            break;
    }
}

bool fus_value_detach(struct fus_value_t value, int refcount, bool free_if_no_refs){
    switch(value.type){
        case FUS_TYPE_STR:
            return fus_str_detach(value.u.s, refcount, free_if_no_refs);
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            return fus_arr_detach(value.u.a, refcount, free_if_no_refs);
        default:
            break;
    }
    return false;
}



void fus_value_repr_atom(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos){
    switch(value.type){
        case FUS_TYPE_STR: {
            struct fus_str_t *s = value.u.s;
            fprintf(f, "\"");
            if(s != NULL){
                // fprintf(f, "<%i>", s->header.refcount);
                fprintf(f, "%s", s->s);
            }
            fprintf(f, "\"");
            break;
        }
        case FUS_TYPE_FUN:
        case FUS_TYPE_ARR:
        case FUS_TYPE_ERR:
        case FUS_TYPE_OBJ:
        case FUS_TYPE_CODE:
            fprintf(f, "%s%s%s", FUS_TYPE_TXT_OPEN[value.type], fus_arr_len(value.u.a) > 0? "...": "", FUS_TYPE_TXT_CLOSE[value.type]);
            break;
        case FUS_TYPE_VOID: fprintf(f, "%s", "%void"); break;
        case FUS_TYPE_BOOL: fprintf(f, "%s", value.u.b? "%true": "%false"); break;
        case FUS_TYPE_INT: fprintf(f, "%i", value.u.i); break;
        case FUS_TYPE_ACTION: fprintf(f, "<ACTION %i>", value.u.i); break;
        case FUS_TYPE_SYM: fprintf(f, "`%s", fus_nametable_get_name(nametable, value.u.y)); break;
        default: fprintf(f, "<UNKNOWN: %i>", value.type); break;
    }
}

int fus_value_repr(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos, int indent){
    return fus_value_repr_maxdepth(f, value, nametable, action_infos, indent, -1);
}

int fus_value_repr_maxdepth(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos, int indent,
    int maxdepth
){
    struct fus_walk_t walk = fus_walk_start(value);
    const char *s_break = indent == 0? "": "\n";
    const char *s_separator = indent == 0? " ": "\n";

    while(walk.state != FUS_WALK_STATE_DONE){
        for(int i = 0; i < walk.depth * indent; i++)fprintf(f, " ");

        if(walk.parent.type == FUS_TYPE_OBJ && walk.parent.u.a->walk_child_i % 2 == 0){
            fus_value_repr_atom(f, walk.value, nametable, action_infos);
            RET_IF_NZ(fus_walk_step(&walk));
            fprintf(f, " ");
        }

        bool was_open = false;
        if(walk.state == FUS_WALK_STATE_OPEN){
            if(maxdepth >= 0 && walk.state == FUS_WALK_STATE_OPEN && walk.depth > maxdepth){
                fus_value_repr_atom(f, walk.value, nametable, action_infos);
                RET_IF_NZ(fus_walk_dont_open(&walk));
            }else{
                was_open = true;
                fprintf(f, "%s", FUS_TYPE_TXT_OPEN[walk.value.type]);
                if(indent > 0){
                    fprintf(f, "%s", s_break);
                    for(int i = 0; i < (walk.depth + 1) * indent; i++)fprintf(f, " ");
                    fprintf(f, "#refcount=%i", walk.value.u.a->header.refcount);
                }
            }
        }else if(walk.state == FUS_WALK_STATE_CLOSE){
            fprintf(f, "%s", FUS_TYPE_TXT_CLOSE[walk.value.type]);
        }else{
            fus_value_repr_atom(f, walk.value, nametable, action_infos);
        }

        RET_IF_NZ(fus_walk_step(&walk));

        if(was_open || walk.state == FUS_WALK_STATE_CLOSE)fprintf(f, "%s", s_break);
        else if(walk.state != FUS_WALK_STATE_DONE)fprintf(f, "%s", s_separator);
    }
    return 0;
}


int fus_value_scan(struct fus_value_t value, const char *msg, ...){
    int e = 0;

    va_list arg;
    va_start(arg, msg);

    struct fus_walk_t walk = fus_walk_start(value);

    /* ibysaofcx* */

    const char *s = msg;
    while(*s != '\0'){
        #define SCAN_ERR_INFO() ERR_INFO(); fprintf(stderr, "@ \"%s\": ", s)

        #define EXPECT_STATE(expected_state) if(walk.state != FUS_WALK_STATE_##expected_state){ \
            SCAN_ERR_INFO(); fprintf(stderr, "Walk has state %s, expected %s\n", \
                fus_walk_state_name(walk.state), fus_walk_state_name(FUS_WALK_STATE_##expected_state)); \
            e = 2; break; \
        }

        #define EXPECT_TYPE(expected_type) if(walk.value.type != FUS_TYPE_##expected_type){ \
            SCAN_ERR_INFO(); fprintf(stderr, "Walked value has type %c, expected %c\n", \
                fus_type_to_c(walk.value.type), fus_type_to_c(FUS_TYPE_##expected_type)); \
            e = 2; break; \
        }

        if(s[0] == ' '){
            /* skip whitespace */
            s++; continue;
        }

        if(walk.state == FUS_WALK_STATE_ATOM || walk.state == FUS_WALK_STATE_OPEN){
            if(s[0] == 'i'){
                s++;
                EXPECT_TYPE(INT);
                int *i_ptr = va_arg(arg, int*);
                if(i_ptr != NULL)*i_ptr = walk.value.u.i;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == 'i' || s[0] == 'y'){
                s++;
                EXPECT_TYPE(SYM);
                int *y_ptr = va_arg(arg, int*);
                if(y_ptr != NULL)*y_ptr = walk.value.u.y;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == 'b'){
                s++;
                EXPECT_TYPE(BOOL);
                bool *b_ptr = va_arg(arg, bool*);
                if(b_ptr != NULL)*b_ptr = walk.value.u.b;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == 'a'){
                s++;
                EXPECT_TYPE(ARR);
                struct fus_arr_t **a_ptr = va_arg(arg, struct fus_arr_t**);
                if(a_ptr != NULL)*a_ptr = walk.value.u.a;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == 's'){
                s++;
                EXPECT_TYPE(STR);
                struct fus_str_t **s_ptr = va_arg(arg, struct fus_str_t**);
                if(s_ptr != NULL)*s_ptr = walk.value.u.s;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == '*'){
                s++;
                struct fus_value_t *value_ptr = va_arg(arg, struct fus_value_t*);
                if(value_ptr != NULL)*value_ptr = walk.value;
                RET_IF_NZ(fus_walk_continue(&walk));
                continue;
            }else if(s[0] == '\'' && s[1] == '('){
                s+=2;
                EXPECT_TYPE(ARR);
                RET_IF_NZ(fus_walk_open(&walk));
                continue;
            }
        }

        if(s[0] == ')'){
            s++;
            if(walk.state != FUS_WALK_STATE_CLOSE){
                // SCAN_ERR_INFO(); fprintf(stderr, "Early close!\n");
                RET_IF_NZ(fus_walk_close(&walk));
            }
            RET_IF_NZ(fus_walk_continue(&walk));
            continue;
        }

        SCAN_ERR_INFO(); fprintf(stderr, "Syntax error\n");
        e = 2;
        break;
    }

    if(walk.state != FUS_WALK_STATE_DONE){
        e = 2;
        ERR_INFO(); fprintf(stderr, "Walk finished with state %s, expected DONE\n", fus_walk_state_name(walk.state));
    }

    va_end(arg);
    return e;
}

bool fus_value_uses_arr(struct fus_value_t value){
    return
        value.type == FUS_TYPE_FUN ||
        value.type == FUS_TYPE_ARR ||
        value.type == FUS_TYPE_ERR ||
        value.type == FUS_TYPE_OBJ ||
        value.type == FUS_TYPE_CODE
    ;
}
