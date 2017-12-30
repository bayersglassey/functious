#ifndef _FUS_GEOM_H_
#define _FUS_GEOM_H_

#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "fus/value.h"

struct fus_geom_frame_t {
    int global_pos[4];
    int global_rot;
    int pos[4];
    int rot;
    SDL_Color c;
    struct fus_arr_t *code;
    int code_index;
    struct fus_geom_frame_t *parent;
    struct fus_arr_t *stack;
};

struct fus_geom_frame_t *fus_geom_frame_create(struct fus_arr_t *code, struct fus_geom_frame_t *parent);
void fus_geom_frame_repr(FILE *f, struct fus_geom_frame_t *frame, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos);


int parse_rot(struct fus_value_t value, int *rot_ptr);
int parse_pos(struct fus_value_t value, int *pos);
int parse_color(struct fus_value_t value, SDL_Color *c_ptr);
int parse_rect(struct fus_value_t value, SDL_Rect *r_ptr);

void fus_geom_plot(int v[4], int w[2]);
int fus_geom_rotate_pos(int pos[4], int rot);
int fus_geom_rotate_rect(SDL_Rect *rect, int rot);

int fus_geom_draw_prismel(struct fus_geom_frame_t *frame, SDL_Renderer *renderer, int n_rects[3], SDL_Rect *rects[3]);
int fus_geom_draw_sq(struct fus_geom_frame_t *frame, SDL_Renderer *renderer);
int fus_geom_draw_tri(struct fus_geom_frame_t *frame, SDL_Renderer *renderer);

int fus_geom_render(struct fus_arr_t *code,
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    SDL_Renderer *renderer, int rot
);

#endif