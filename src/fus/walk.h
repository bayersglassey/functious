#ifndef _FUS_WALK_H_
#define _FUS_WALK_H_

#include "fus/value.h"


#define FUS_WALK_STATE_ATOM   0
#define FUS_WALK_STATE_OPEN   1
#define FUS_WALK_STATE_CLOSE  2
#define FUS_WALK_STATE_DONE   3

struct fus_walk_t {
    int state;
    int depth;
    struct fus_value_t value;
    struct fus_value_t parent;
};


const char *fus_walk_state_name(int state);

struct fus_walk_t fus_walk_start(struct fus_value_t value);
struct fus_walk_t fus_walk_enter(struct fus_value_t value, int depth, struct fus_value_t parent);
int fus_walk_open(struct fus_walk_t *walk);
int fus_walk_close(struct fus_walk_t *walk);
int fus_walk_continue(struct fus_walk_t *walk);
int fus_walk_dont_open(struct fus_walk_t *walk);
int fus_walk_step(struct fus_walk_t *walk);

#endif