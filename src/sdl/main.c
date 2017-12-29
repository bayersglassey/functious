
#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "util/util.h"
#include "fus/value.h"
#include "fus/serializer.h"


#define SCW 640
#define SCH 400

int parse_rot(struct fus_value_t value, int *rot_ptr){
    RET_IF_NZ(fus_value_scan(value, "i", rot_ptr));
    return 0;
}

int parse_pos(struct fus_value_t value, int *pos){
    RET_IF_NZ(fus_value_scan(value, "'(iiii)", &pos[0], &pos[1], &pos[2], &pos[3]));
    return 0;
}

int parse_color(struct fus_value_t value, SDL_Color *c_ptr){
    int r, g, b;
    RET_IF_NZ(fus_value_scan(value, "'(iii)", &r, &g, &b));
    c_ptr->r = (Uint8)r;
    c_ptr->g = (Uint8)g;
    c_ptr->b = (Uint8)b;
    c_ptr->a = 255;
    return 0;
}

int parse_rect(struct fus_value_t value, SDL_Rect *r_ptr){
    RET_IF_NZ(fus_value_scan(value, "'(iiii)", &r_ptr->x, &r_ptr->y, &r_ptr->w, &r_ptr->h));
    return 0;
}

void fus_geom_plot(int v[4], int w[2]){
    w[0] =  (v[0] + v[1]) * 2 + v[2];
    w[1] = -(v[3] + v[2]) * 2 - v[1];
}

int fus_geom_rotate_pos(int pos[4], int rot){
    /* Rotates pos counter-clockwise by 30*rot degrees. */
    rot = INT_REM(rot, 12);
    while(rot > 0){
        int a = pos[0];
        int b = pos[1];
        int c = pos[2];
        int d = pos[3];
        pos[0] = -d;
        pos[1] = a;
        pos[2] = b+d;
        pos[3] = c;
        rot--;
    }
    return 0;
}

int fus_geom_rotate_rect(SDL_Rect *rect, int rot){
    /* Rotates rect counter-clockwise by 90*rot degrees.
    Assumes: 0 <= rot < 4 */

    int x = rect->x;
    int y = rect->y;
    int w = rect->w;
    int h = rect->h;
    switch(rot){
        case 0:
            break;
        case 1:
            rect->x =  y;
            rect->y = -x - w;
            rect->w =  h;
            rect->h =  w;
            break;
        case 2:
            rect->x = -x - w;
            rect->y = -y - h;
            break;
        case 3:
            rect->x = -y - h;
            rect->y =  x;
            rect->w =  h;
            rect->h =  w;
            break;
        default:
            ERR_INFO(); fprintf(stderr, "Expected 0 <= rot < 4, but got rot = %i\n", rot);
            return 2;
    }
    return 0;
}

struct fus_geom_frame_t {
    int global_pos[4];
    int global_rot;
    int pos[4];
    int rot;
    SDL_Color c;
    struct fus_arr_t *code;
    int code_index;
    struct fus_geom_frame_t *parent;
};

int fus_geom_draw_prismel(struct fus_geom_frame_t *frame, SDL_Renderer *renderer, int n_rects[3], SDL_Rect *rects[3]){
    int zoom = 3;

    SDL_Color *c = &frame->c;
    RET_IF_SDL_ERR(SDL_SetRenderDrawColor(renderer, c->r, c->g, c->b, c->a));

    int pos[4];
    for(int i = 0; i < 4; i++)pos[i] = frame->pos[i];
    RET_IF_NZ(fus_geom_rotate_pos(pos, frame->global_rot));
    for(int i = 0; i < 4; i++)pos[i] += frame->global_pos[i];

    int pos2d[2];
    fus_geom_plot(pos, pos2d);

    int cx = SCW / 2;
    int cy = SCH / 2;

    int rot = INT_REM(frame->rot + frame->global_rot, 12);
    int rot_major = INT_QUO(rot, 3);
    int rot_minor = INT_REM(rot, 3);

    {
        int i = rot_minor;
        for(int j = 0; j < n_rects[i]; j++){
            SDL_Rect r = rects[i][j];
            RET_IF_NZ(fus_geom_rotate_rect(&r, rot_major));
            r.x += pos2d[0];
            r.y += pos2d[1];
            r.x *= zoom;
            r.y *= zoom;
            r.w *= zoom;
            r.h *= zoom;
            r.x += cx;
            r.y += cy;
            RET_IF_SDL_ERR(SDL_RenderFillRect(renderer, &r));
        }
    }

    return 0;
}

int fus_geom_draw_sq(struct fus_geom_frame_t *frame, SDL_Renderer *renderer){
    int n_rects[3] = {1, 2, 2};
    SDL_Rect rects0[] = {
        { 0, -2, 2, 2}
    };
    SDL_Rect rects1[] = {
        {-1, -2, 3, 1},
        { 0, -3, 1, 3}
    };
    SDL_Rect rects2[] = {
        {-2, -2, 3, 1},
        {-1, -3, 1, 3}
    };
    SDL_Rect *rects[3] = {rects0, rects1, rects2};
    return fus_geom_draw_prismel(frame, renderer, n_rects, rects);
}

int fus_geom_draw_tri(struct fus_geom_frame_t *frame, SDL_Renderer *renderer){
    int n_rects[3] = {1, 1, 1};
    SDL_Rect rects0[] = {
        { 0, -1, 2, 1}
    };
    SDL_Rect rects1[] = {
        { 0, -2, 1, 2}
    };
    SDL_Rect rects2[] = {
        {-1, -2, 2, 1}
    };
    SDL_Rect *rects[3] = {rects0, rects1, rects2};
    return fus_geom_draw_prismel(frame, renderer, n_rects, rects);
}

struct fus_geom_frame_t *fus_geom_frame_create(struct fus_arr_t *code, struct fus_geom_frame_t *parent){
    struct fus_geom_frame_t *frame = malloc(sizeof(*frame));
    memset(frame, 0, sizeof(*frame));
    frame->code = code;
    frame->parent = parent;
    if(parent != NULL){
        for(int i = 0; i < 4; i++)frame->global_pos[i] = parent->pos[i];
        RET_NULL_IF_NZ(fus_geom_rotate_pos(frame->global_pos, parent->global_rot));
        for(int i = 0; i < 4; i++)frame->global_pos[i] += parent->global_pos[i];
        frame->global_rot = parent->rot + parent->global_rot;
        frame->c = parent->c;
    }
    return frame;
}

void fus_geom_frame_repr(FILE *f, struct fus_geom_frame_t *frame, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos){
    if(frame == NULL){fprintf(f, "$()"); return;}
    fprintf(f, "$(");
    fprintf(f, " `global_pos '(%i %i %i %i)", frame->global_pos[0], frame->global_pos[1], frame->global_pos[2], frame->global_pos[3]);
    fprintf(f, " `global_rot %i", frame->global_rot);
    fprintf(f, " `pos '(%i %i %i %i)", frame->pos[0], frame->pos[1], frame->pos[2], frame->pos[3]);
    fprintf(f, " `rot %i", frame->rot);
    fprintf(f, " `c '(%i %i %i)", frame->c.r, frame->c.g, frame->c.b);
    fprintf(f, " `code_index %i", frame->code_index);

    //fprintf(f, " `code ");
    //fus_value_repr(f, fus_value_arr(frame->code), nametable, action_infos, 0);

    //fprintf(f, " `parent ");
    //fus_geom_frame_repr(f, frame->parent, nametable, action_infos);

    fprintf(f, ")");
}

int fus_geom_render(struct fus_arr_t *code, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos, SDL_Renderer *renderer, int rot){
    struct fus_geom_frame_t *frame = fus_geom_frame_create(code, NULL);
    frame->global_rot += rot;

    #define GET_SYM(s) fus_nametable_get_y(nametable, s, strlen(s))

    int depth = 0;
    while(frame != NULL){
        struct fus_arr_t *code = frame->code;
        int code_len = fus_arr_len(code);
        if(code_len % 2 != 0){
            ERR_INFO(); fprintf(stderr, "Code len was %i, not divisible by 2\n", code_len);
            return 2;
        }
        if(frame->code_index >= code_len){
            frame = frame->parent;
            if(frame == NULL){
                for(int i = 0; i < depth; i++)printf("  ");
                printf("end\n");
            }else{
                depth--;
                for(int i = 0; i < depth; i++)printf("  ");
                printf("<-\n");
            }
            continue;
        }

        for(int i = 0; i < depth; i++)printf("  ");
        printf("frame = ");
        fus_geom_frame_repr(stdout, frame, nametable, action_infos);
        printf("\n");

        struct fus_value_t value = fus_arr_get(code, frame->code_index);

        int y;
        RET_IF_NZ(fus_value_scan(value, "y", &y));

        struct fus_value_t value_arg = fus_arr_get(code, frame->code_index + 1);

        for(int i = 0; i < depth; i++)printf("  ");
        printf("-> %s: ", fus_nametable_get_name(nametable, y));
        if(y == GET_SYM("call")){
            fus_value_repr_atom(stdout, value_arg, nametable, action_infos);
        }else{
            fus_value_repr(stdout, value_arg, nametable, action_infos, 0);
        }
        printf("\n");

        if(y == GET_SYM("color")){
            RET_IF_NZ(parse_color(value_arg, &frame->c));
        }else if(y == GET_SYM("pos")){
            int pos[4];
            RET_IF_NZ(parse_pos(value_arg, pos));
            for(int i = 0; i < 4; i++){
                frame->pos[i] = pos[i];
            }
        }else if(y == GET_SYM("rot")){
            int rot;
            RET_IF_NZ(parse_rot(value_arg, &rot));
            frame->rot = rot;
        }else if(y == GET_SYM("call")){
            struct fus_arr_t *new_code;
            RET_IF_NZ(fus_value_scan(value_arg, "a", &new_code));
            struct fus_geom_frame_t *new_frame = fus_geom_frame_create(new_code, frame);
            if(new_frame == NULL)return 1;

            frame->code_index += 2;
            frame = new_frame;
            depth++;
            continue;
        }else if(y == GET_SYM("draw")){
            int draw_y;
            RET_IF_NZ(fus_value_scan(value_arg, "y", &draw_y));
            if(draw_y == GET_SYM("sq")){
                RET_IF_NZ(fus_geom_draw_sq(frame, renderer));
            }else if(draw_y == GET_SYM("tri")){
                RET_IF_NZ(fus_geom_draw_tri(frame, renderer));
            }else{ERR_INFO(); fprintf(stderr, "Unrecognized draw sym\n"); return 2;}
        }else{ERR_INFO(); fprintf(stderr, "Unrecognized sym\n"); return 2;}

        frame->code_index += 2;
    }
    return 0;
}

int fus_geom_app(SDL_Renderer *renderer, int n_args, char *args[]){
    struct fus_serializer_t *serializer;
    RET_IF_NZ(fus_serializer_argparse(FUS_SERIALIZER_FRAME_TYPE_PAREN, n_args, args, &serializer));

    struct fus_nametable_t *nametable = serializer->nametable;
    struct fus_action_info_t *action_infos = serializer->action_infos;

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));

    printf("GOT: "); fus_value_repr(stdout, value, nametable, action_infos, 2); printf("\n");

    struct fus_arr_t *code;
    RET_IF_NZ(fus_value_scan(value, "a", &code));

    SDL_Event event;

    int rot = 0;
    bool loop = true;
    bool refresh = true;
    bool keydown_shift = false;
    int keydown_l = 0;
    int keydown_r = 0;
    while(loop){
        if(refresh){
            refresh = false;
            RET_IF_SDL_ERR(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
            RET_IF_SDL_ERR(SDL_RenderClear(renderer));
            RET_IF_NZ(fus_geom_render(code, nametable, action_infos, renderer, rot));
            SDL_RenderPresent(renderer);
        }
        SDL_PollEvent(&event);
        switch(event.type){
            case SDL_KEYDOWN:
                if(event.key.keysym.sym == SDLK_ESCAPE)loop = false;
                if(event.key.keysym.sym == SDLK_0){rot = 0; refresh = true;}
                if(event.key.keysym.sym == SDLK_LEFT && keydown_l == 0)keydown_l = 2;
                if(event.key.keysym.sym == SDLK_RIGHT && keydown_r == 0)keydown_r = 2;
                if(event.key.keysym.sym == SDLK_LSHIFT || event.key.keysym.sym == SDLK_RSHIFT)keydown_shift = true;
                break;
            case SDL_KEYUP:
                if(event.key.keysym.sym == SDLK_LEFT)keydown_l = 0;
                if(event.key.keysym.sym == SDLK_RIGHT)keydown_r = 0;
                if(event.key.keysym.sym == SDLK_LSHIFT || event.key.keysym.sym == SDLK_RSHIFT)keydown_shift = false;
                break;
            case SDL_QUIT: loop = false; break;
            default: break;
        }
        if(keydown_l >= (keydown_shift? 2: 1)){rot += 1; refresh = true; keydown_l = 1;}
        if(keydown_r >= (keydown_shift? 2: 1)){rot -= 1; refresh = true; keydown_r = 1;}
    }
    return 0;
}

int main(int n_args, char *args[]){
    int e = 0;
    if(SDL_Init(SDL_INIT_VIDEO)){
        e = 1;
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
    }else{
        SDL_Window *window = SDL_CreateWindow("Hello World!",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            SCW, SCH, SDL_WINDOW_SHOWN);

        if(!window){
            e = 1;
            fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        }else{
            SDL_Renderer *renderer = SDL_CreateRenderer(window, -1,
                SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

            if(!renderer){
                e = 1;
                fprintf(stderr, "SDL_CreateRenderer error: %s\n", SDL_GetError());
            }else{
                e = fus_geom_app(renderer, n_args, args);
                SDL_DestroyRenderer(renderer);
            }
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }
    fprintf(stderr, "Exiting with code: %i\n", e);
    return e;
}
