
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>

#include "util/util.h"
#include "nametable.h"
#include "builtin.h"
#include "action.h"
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



/* creation: */

struct fus_value_t fus_value_void(){
    struct fus_value_t value;
    value.type = FUS_TYPE_BUILTIN;
    value.u.n = FUS_BUILTIN_VOID;
    return value;
}

struct fus_value_t fus_value_builtin(enum fus_builtin_e n){
    struct fus_value_t value;
    value.type = FUS_TYPE_BUILTIN;
    value.u.n = n;
    return value;
}

struct fus_value_t fus_value_action(enum fus_action_e x){
    struct fus_value_t value;
    value.type = FUS_TYPE_ACTION;
    value.u.x = x;
    return value;
}

struct fus_value_t fus_value_type(enum fus_type_e t){
    struct fus_value_t value;
    value.type = FUS_TYPE_TYPE;
    value.u.t = t;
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

struct fus_value_t fus_value_sym(int y){
    struct fus_value_t value;
    value.type = FUS_TYPE_SYM;
    value.u.y = y;
    return value;
}

struct fus_value_t fus_value_arr(struct fus_arr_t *a){
    struct fus_value_t value;
    value.type = FUS_TYPE_ARR;
    value.u.a = a;
    return value;
}

struct fus_value_t fus_value_str(struct fus_str_t *s){
    struct fus_value_t value;
    value.type = FUS_TYPE_STR;
    value.u.s = s;
    return value;
}



/* fus_value_t */

struct fus_value_t fus_value(enum fus_type_e type){
    switch(type){
        case FUS_TYPE_ACTION: return fus_value_action(FUS_ACTION_NONE);
        case FUS_TYPE_TYPE: return fus_value_type(FUS_TYPE_BUILTIN);
        case FUS_TYPE_BOOL: return fus_value_bool(false);
        case FUS_TYPE_INT: return fus_value_int(0);
        case FUS_TYPE_SYM: return fus_value_sym(0);
        case FUS_TYPE_ARR: return fus_value_arr(NULL);
        case FUS_TYPE_STR: return fus_value_str(NULL);
        default:
        case FUS_TYPE_BUILTIN: return fus_value_builtin(FUS_BUILTIN_VOID);
    }
}

struct fus_value_header_t *fus_value_get_header(struct fus_value_t value){
    switch(value.type){
        case FUS_TYPE_ARR:
            return value.u.a != NULL? &value.u.a->header: NULL;
        case FUS_TYPE_STR:
            return value.u.s != NULL? &value.u.s->header: NULL;
        default:
            return NULL;
    }
}

void fus_value_attach(struct fus_value_t value, int refcount){
    switch(value.type){
        case FUS_TYPE_ARR:
            fus_arr_attach(value.u.a, refcount); break;
        case FUS_TYPE_STR:
            fus_str_attach(value.u.s, refcount); break;
        default:
            break;
    }
}

bool fus_value_detach(struct fus_value_t value, int refcount, bool free_if_no_refs){
    switch(value.type){
        case FUS_TYPE_ARR:
            return fus_arr_detach(value.u.a, refcount, free_if_no_refs);
        case FUS_TYPE_STR:
            return fus_str_detach(value.u.s, refcount, free_if_no_refs);
        default:
            break;
    }
    return false;
}


void fus_arr_repr_open(FILE *f, struct fus_arr_t *a){
    enum fus_builtin_e label = fus_arr_get_label(a);
    if(label == FUS_BUILTIN_VOID){
        fprintf(f, "'(");
    }else if(label == FUS_BUILTIN_OBJ){
        fprintf(f, "$(");
    }else if(label == FUS_BUILTIN_CODE){
        fprintf(f, "{");
    }else{
        fprintf(f, "%%%s(", fus_builtin_get_name(label));
    }
}

void fus_arr_repr_close(FILE *f, struct fus_arr_t *a){
    enum fus_builtin_e label = fus_arr_get_label(a);
    if(label == FUS_BUILTIN_CODE){
        fprintf(f, "}");
    }else{
        fprintf(f, ")");
    }
}

void fus_value_repr_atom(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos){
    switch(value.type){
        case FUS_TYPE_BUILTIN: fprintf(f, "%%%s", fus_builtin_get_name(value.u.n)); break;
        case FUS_TYPE_ACTION: fprintf(f, "%%%s", fus_action_get_name(value.u.x)); break;
        case FUS_TYPE_TYPE: fprintf(f, "%%%s", fus_type_get_name(value.u.t)); break;
        case FUS_TYPE_BOOL: fprintf(f, "%%%s", value.u.b? "true": "false"); break;
        case FUS_TYPE_INT: fprintf(f, "%i", value.u.i); break;
        case FUS_TYPE_SYM: fprintf(f, "`%s", fus_nametable_get_name(nametable, value.u.y)); break;
        case FUS_TYPE_ARR: {
            fus_arr_repr_open(f, value.u.a);
            if(fus_arr_len(value.u.a) > 0)fprintf(f, "...");
            fus_arr_repr_close(f, value.u.a);
            break;
        }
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
        struct fus_value_t parent = walk.parent;

        if(parent.type == FUS_TYPE_ARR && parent.u.a->label == FUS_BUILTIN_OBJ && parent.u.a->walk_child_i % 2 == 0){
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
                fus_arr_repr_open(f, walk.value.u.a);
                if(indent > 0){
                    fprintf(f, "%s", s_break);
                    for(int i = 0; i < (walk.depth + 1) * indent; i++)fprintf(f, " ");
                    fprintf(f, "#refcount=%i", walk.value.u.a->header.refcount);
                }
            }
        }else if(walk.state == FUS_WALK_STATE_CLOSE){
            fus_arr_repr_close(f, walk.value.u.a);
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

    /* types: n x t b i y a s */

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

        #define IF_FIND(_c, _T, _t, _uu) if(s[0] == _c){ \
            s++; \
            EXPECT_TYPE(_T); \
            _t *_uu##_ptr = va_arg(arg, _t*); \
            if(_uu##_ptr != NULL)*_uu##_ptr = walk.value.u._uu; \
            RET_IF_NZ(fus_walk_continue(&walk)); \
            continue; \
        }

        if(s[0] == ' '){
            /* skip whitespace */
            s++; continue;
        }

        if(walk.state == FUS_WALK_STATE_ATOM || walk.state == FUS_WALK_STATE_OPEN){
            IF_FIND('x', ACTION, enum fus_action_e, x)
            else IF_FIND('n', BUILTIN, enum fus_builtin_e, n)
            else IF_FIND('t', TYPE, enum fus_type_e, t)
            else IF_FIND('b', BOOL, bool, b)
            else IF_FIND('i', INT, int, i)
            else IF_FIND('y', SYM, int, y)
            else IF_FIND('a', ARR, struct fus_arr_t *, a)
            else IF_FIND('s', STR, struct fus_str_t *, s)
            else if(s[0] == '*'){
                s++;
                struct fus_value_t *value_ptr = va_arg(arg, struct fus_value_t *);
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

bool fus_value_is_void(struct fus_value_t value){
    return value.type == FUS_TYPE_BUILTIN && value.u.n == FUS_BUILTIN_VOID;
}
bool fus_value_is_err(struct fus_value_t value){
    return value.type == FUS_TYPE_BUILTIN && (
        value.u.n == FUS_BUILTIN_ERR ||
        value.u.n == FUS_BUILTIN_ERR_EMPTY
    );
}

const char *fus_type_get_name(enum fus_type_e t){
    return "<IMPLEMENT PLZ>";
}
