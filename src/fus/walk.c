
#include <stdbool.h>
#include <stdio.h>

#include "util/util.h"
#include "fus/walk.h"
#include "fus/value.h"



const char *fus_walk_state_name(int state){
    if(state == FUS_WALK_STATE_ATOM)return "ATOM";
    if(state == FUS_WALK_STATE_OPEN)return "OPEN";
    if(state == FUS_WALK_STATE_CLOSE)return "CLOSE";
    if(state == FUS_WALK_STATE_DONE)return "DONE";
    return "UNKNOWN";
}


struct fus_walk_t fus_walk_start(struct fus_value_t value){
    return fus_walk_enter(value, 0, fus_value_void());
}

struct fus_walk_t fus_walk_enter(struct fus_value_t value, int depth, struct fus_value_t parent){
    struct fus_walk_t walk;
    walk.depth = depth;
    walk.value = value;
    walk.parent = parent;
    if(
        (
            value.type == FUS_TYPE_FUN ||
            value.type == FUS_TYPE_ARR ||
            value.type == FUS_TYPE_ERR ||
            value.type == FUS_TYPE_OBJ ||
            value.type == FUS_TYPE_CODE
        ) && value.u.a != NULL
    ){
        value.u.a->walk_child_i = 0;
        value.u.a->walk_parent = parent;
        walk.state = FUS_WALK_STATE_OPEN;
    }else{
        walk.state = FUS_WALK_STATE_ATOM;
    }
    return walk;
}

int fus_walk_open(struct fus_walk_t *walk){
    struct fus_value_t value = walk->value;
    if(!fus_value_uses_arr(value)){
        ERR_INFO(); fprintf(stderr, "Can't open value of type %c\n", fus_type_to_c(value.type));
        return 2;
    }
    struct fus_arr_t *a = value.u.a;
    int a_len = fus_arr_len(a);
    if(a_len > 0){
        struct fus_value_t child = fus_arr_get_first(a);
        *walk = fus_walk_enter(child, walk->depth + 1, value);
    }else{
        walk->state = FUS_WALK_STATE_CLOSE;
    }
    return 0;
}

int fus_walk_close(struct fus_walk_t *walk){
    struct fus_value_t parent = walk->parent;
    if(parent.type == FUS_TYPE_VOID){
        /* No parent, end walk */
        walk->value = parent;
        walk->state = FUS_WALK_STATE_DONE;
        return 0;
    }

    if(!fus_value_uses_arr(parent)){
        ERR_INFO(); fprintf(stderr, "Can't close with parent value of type %c\n", fus_type_to_c(parent.type));
        return 2;
    }
    struct fus_arr_t *a = parent.u.a;

    walk->value = parent;
    walk->parent = a->walk_parent;
    walk->state = FUS_WALK_STATE_CLOSE;
    walk->depth--;

    /* Reset parent's walk-related stuff */
    a->walk_child_i = 0;
    a->walk_parent = fus_value_void();

    return 0;
}

int fus_walk_continue(struct fus_walk_t *walk){
    struct fus_value_t parent = walk->parent;
    if(parent.type == FUS_TYPE_VOID){
        /* No parent, end walk */
        walk->value = parent;
        walk->state = FUS_WALK_STATE_DONE;
        return 0;
    }

    if(!fus_value_uses_arr(parent)){
        ERR_INFO(); fprintf(stderr, "Can't continue with parent value of type %c\n", fus_type_to_c(parent.type));
        return 2;
    }

    struct fus_arr_t *a = parent.u.a;
    int a_len = fus_arr_len(a);

    if(a->walk_child_i >= a_len - 1){
        /* Parent has no more children, so close it */
        return fus_walk_close(walk);
    }else{
        /* Walk to parent's next child */
        a->walk_child_i++;
        struct fus_value_t child = fus_arr_get(a, a->walk_child_i);
        *walk = fus_walk_enter(child, walk->depth, parent);
    }
    return 0;
}

int fus_walk_dont_open(struct fus_walk_t *walk){
    /* Should probably be rewritten from scratch, although open+close has basically the same effect as not opening it */
    RET_IF_NZ(fus_walk_open(walk));
    RET_IF_NZ(fus_walk_close(walk));
    return 0;
}

int fus_walk_step(struct fus_walk_t *walk){
    if(walk->state == FUS_WALK_STATE_OPEN){
        /* Walk to first child */
        return fus_walk_open(walk);
    }else if(walk->state == FUS_WALK_STATE_ATOM || walk->state == FUS_WALK_STATE_CLOSE){
        /* Continue walking through parent */
        return fus_walk_continue(walk);
    }else{
        ERR_INFO(); fprintf(stderr, "No next walk from state %i (%s)\n", walk->state, fus_walk_state_name(walk->state));
        return 2;
    }
    return 0;
}

