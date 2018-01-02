
#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "util/util.h"
#include "fus/value.h"
#include "geom.h"


#define SCW 640
#define SCH 400


const int DEBUG_RENDER = 1; /* levels: 0, 1, 2 */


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

bool fus_geom_pos_eq(int v[4], int w[4]){
    for(int i = 0; i < 4; i++){
        if(v[i] != w[i])return false;
    }
    return true;
}

void fus_geom_pos_repr(FILE *f, int pos[4]){
    fprintf(f, "(%i %i %i %i)", pos[0], pos[1], pos[2], pos[3]);
}

void fus_geom_pos_rot(int pos[4], int rot){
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
}

void fus_geom_pos_mul(int pos[4], int mul[4], bool test){
    if(!test){
        printf("POS MUL: ");
        fus_geom_pos_repr(stdout, pos);
        printf(" * ");
        fus_geom_pos_repr(stdout, mul);
    }

    /* Multiplies pos by mul. */
    int ap = pos[0];
    int bp = pos[1];
    int cp = pos[2];
    int dp = pos[3];
    int am = mul[0];
    int bm = mul[1];
    int cm = mul[2];
    int dm = mul[3];
    /*
    (a b c d)(A B C D) = (
        aA - bD - cC - dB - dD
        aB + bA - cD - dC
        aC + bB + bD + cA + cC + dB
        aD + bC + cB + cD + dA + dC
    )
    */
    pos[0] = ap*am - bp*dm - cp*cm - dp*bm - dp*dm;
    pos[1] = ap*bm + bp*am - cp*dm - dp*cm;
    pos[2] = ap*cm + bp*bm + bp*dm + cp*am + cp*cm + dp*bm;
    pos[3] = ap*dm + bp*cm + cp*bm + cp*dm + dp*am + dp*cm;

    if(!test){
        printf(" = ");
        fus_geom_pos_repr(stdout, pos);
        printf("\n");
    }
}

int fus_geom_pos_mul_test(){
    #define ASSERT_POS_MUL_EQ(pos, mul, result, fail) do{ \
        fus_geom_pos_mul(pos, mul, true); \
        if(!fus_geom_pos_eq(pos, result)){ \
            ERR_INFO(); \
            fprintf(stderr, "Failed equality test."); \
            fus_geom_pos_repr(stderr, pos); \
            fprintf(stderr, " != "); \
            fus_geom_pos_repr(stderr, result); \
            fprintf(stderr, "\n"); \
            fail++; \
        } \
    }while(0)

    int fail = 0;
    {
        int pos[4] = {2, 0, 0, 0};
        int mul[4] = {3, 0, 0, 0};
        int result[4] = {6, 0, 0, 0};
        ASSERT_POS_MUL_EQ(pos, mul, result, fail);
    }
    {
        int pos[4] = {2, 0, 0, 0};
        int mul[4] = {0, 3, 0, 0};
        int result[4] = {0, 6, 0, 0};
        ASSERT_POS_MUL_EQ(pos, mul, result, fail);
    }
    {
        int pos[4] = {0, 2, 0, 0};
        int mul[4] = {0, 3, 0, 0};
        int result[4] = {0, 0, 6, 0};
        ASSERT_POS_MUL_EQ(pos, mul, result, fail);
    }
    return fail;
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

int fus_geom_draw_prismel(struct fus_geom_frame_t *frame, SDL_Renderer *renderer, struct fus_arr_t *prismel){
    int zoom = 3;

    SDL_Color *c = &frame->c;
    RET_IF_SDL_ERR(SDL_SetRenderDrawColor(renderer, c->r, c->g, c->b, c->a));

    int pos[4];
    for(int i = 0; i < 4; i++)pos[i] = frame->pos[i];
    fus_geom_pos_rot(pos, frame->global_rot);
    fus_geom_pos_mul(pos, frame->global_mul, false);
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
        struct fus_arr_t *image;
        RET_IF_NZ(fus_value_scan(fus_arr_get(prismel, i+1), "a", &image));
        int image_len = fus_arr_len(image);
        for(int j = 0; j < image_len; j++){
            SDL_Rect r;
            RET_IF_NZ(parse_rect(fus_arr_get(image, j), &r));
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

/*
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

int fus_geom_draw_diam(struct fus_geom_frame_t *frame, SDL_Renderer *renderer){
    int n_rects[3] = {1, 3, 1};
    SDL_Rect rects0[] = {
        { 1, -1, 2, 1}
    };
    SDL_Rect rects1[] = {
        { 0, -1, 1, 1},
        { 1, -2, 1, 1},
        { 2, -3, 1, 1}
    };
    SDL_Rect rects2[] = {
        { 0, -3, 1, 2}
    };
    SDL_Rect *rects[3] = {rects0, rects1, rects2};
    return fus_geom_draw_prismel(frame, renderer, n_rects, rects);
}
*/

struct fus_geom_frame_t *fus_geom_frame_create(struct fus_arr_t *code, struct fus_geom_frame_t *parent){
    struct fus_geom_frame_t *frame = malloc(sizeof(*frame));
    memset(frame, 0, sizeof(*frame));
    frame->code = code;
    frame->parent = parent;
    if(parent != NULL){
        for(int i = 0; i < 4; i++)frame->global_pos[i] = parent->pos[i];
        fus_geom_pos_rot(frame->global_pos, parent->global_rot);
        fus_geom_pos_mul(frame->global_pos, parent->global_mul, false);
        for(int i = 0; i < 4; i++)frame->global_pos[i] += parent->global_pos[i];

        for(int i = 0; i < 4; i++)frame->global_mul[i] = parent->mul[i];
        fus_geom_pos_mul(frame->global_mul, parent->global_mul, false);

        frame->global_rot = parent->rot + parent->global_rot;
        frame->c = parent->c;
        frame->stack = parent->stack;
        frame->vars = parent->vars;
        RET_NULL_IF_NZ(fus_arr_mkunique(&frame->stack));
        RET_NULL_IF_NZ(fus_arr_mkunique(&frame->vars));
    }else{
        frame->global_mul[0] = 1;
        frame->stack = fus_arr_create(0);
        frame->vars = fus_arr_create(0);
    }
    frame->mul[0] = 1;
    if(frame->stack == NULL)return NULL;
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

    //fprintf(f, " `stack ");
    //fus_value_repr(f, fus_value_arr(frame->stack), nametable, action_infos, 0);

    //fprintf(f, " `vars ");
    //fus_value_repr(f, fus_value_obj(frame->vars), nametable, action_infos, 0);

    //fprintf(f, " `code ");
    //fus_value_repr(f, fus_value_arr(frame->code), nametable, action_infos, 0);

    //fprintf(f, " `parent ");
    //fus_geom_frame_repr(f, frame->parent, nametable, action_infos);

    fprintf(f, ")");
}


int fus_geom_render(struct fus_arr_t *code_root,
    struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos,
    SDL_Renderer *renderer, int rot
){
    if(fus_geom_pos_mul_test() > 0){
        ERR_INFO(); fprintf(stderr, "Failed test: fus_geom_pos_mul_test\n");
        return 2;
    }

    printf("\nGEOM RENDER:\n");

    struct fus_geom_frame_t *frame = fus_geom_frame_create(code_root, NULL);
    frame->global_rot += rot;

    /* skip the `code at the front */
    frame->code_index++;

    #define GET_SYM(s) fus_nametable_get_y(nametable, s, strlen(s))

    #define ASSERT_STACK_NONEMPTY(frame, nametable, action_infos) if(fus_arr_len(frame->stack) == 0){ \
        ERR_INFO(); \
        fprintf(stderr, "Empty frame at %i:\n", frame->code_index); \
        fus_value_repr_maxdepth(stderr, fus_value_arr(frame->code), nametable, action_infos, 2, 0); \
        fprintf(stderr, "\n"); \
        return 2; \
    }

    int depth = 0;
    while(frame != NULL){
        int code_len = fus_arr_len(frame->code);
        if(frame->code_index >= code_len){
            frame = frame->parent;
            if(frame == NULL){
                if(DEBUG_RENDER >= 1){
                    for(int i = 0; i < depth; i++)printf("  ");
                    printf("end\n");
                }
            }else{
                depth--;
                if(DEBUG_RENDER >= 1){
                    for(int i = 0; i < depth; i++)printf("  ");
                    printf("<-\n");
                }
            }
            continue;
        }

        if(DEBUG_RENDER >= 2){
            for(int i = 0; i < depth; i++)printf("  ");
            printf("frame = ");
            fus_geom_frame_repr(stdout, frame, nametable, action_infos);
            printf("\n");
        }

        struct fus_value_t value = fus_arr_get(frame->code, frame->code_index);
        frame->code_index++;

        if(DEBUG_RENDER >= 1){
            for(int i = 0; i < depth; i++)printf("  ");
            printf("-> ");
            fus_value_repr_atom(stdout, value, nametable, action_infos);
            // fus_value_repr(stdout, value, nametable, action_infos, 0);
            printf("\n");
        }

        if(value.type == FUS_TYPE_SYM){
            int y = value.u.y;
            struct fus_value_t value_tos;
            if(y == GET_SYM("lit")){
                struct fus_value_t value_arg = fus_arr_get(frame->code, frame->code_index);
                frame->code_index++;
                RET_IF_NZ(fus_arr_push_r(frame->stack, value_arg));
            }else if(y == GET_SYM("get")){
                struct fus_value_t value_arg = fus_arr_get(frame->code, frame->code_index);
                frame->code_index++;
                int y;
                RET_IF_NZ(fus_value_scan(value_arg, "y", &y));
                struct fus_value_t value_var;
                RET_IF_NZ(fus_obj_get_sym(frame->vars, NULL, y, &value_var));

                RET_IF_NZ(fus_arr_push_r(frame->stack, value_var));
            }else if(y == GET_SYM("set")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));

                struct fus_value_t value_arg = fus_arr_get(frame->code, frame->code_index);
                frame->code_index++;
                int y;
                RET_IF_NZ(fus_value_scan(value_arg, "y", &y));
                struct fus_value_t value_var;
                RET_IF_NZ(fus_obj_set_sym(frame->vars, NULL, y, value_tos));
            }else if(y == GET_SYM("rem")){
                struct fus_value_t value_arg = fus_arr_get(frame->code, frame->code_index);
                frame->code_index++;

                struct fus_str_t *s;
                RET_IF_NZ(fus_value_scan(value_arg, "s", &s));

                if(DEBUG_RENDER >= 1){
                    for(int i = 0; i < depth; i++)printf("  ");
                    printf("REM: %s\n", fus_str_s(s));
                }
            }else if(y == GET_SYM("print")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                printf("TOS: ");
                fus_value_repr(stdout, value_tos, nametable, action_infos, 0);
                printf("\n");
            }else if(y == GET_SYM("printstack")){
                printf("stack: ");
                fus_value_repr(stdout, fus_value_arr(frame->stack), nametable, action_infos, 0);
                printf("\n");
            }else if(y == GET_SYM("printvars")){
                printf("vars: ");
                fus_value_repr(stdout, fus_value_obj(frame->vars), nametable, action_infos, 0);
                printf("\n");
            }else if(y == GET_SYM("setcolor")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                RET_IF_NZ(parse_color(value_tos, &frame->c));
            }else if(y == GET_SYM("setpos")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                int pos[4];
                RET_IF_NZ(parse_pos(value_tos, pos));
                for(int i = 0; i < 4; i++){
                    frame->pos[i] = pos[i];
                }
            }else if(y == GET_SYM("setmul")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                int mul[4];
                RET_IF_NZ(parse_pos(value_tos, mul));
                for(int i = 0; i < 4; i++){
                    frame->mul[i] = mul[i];
                }
            }else if(y == GET_SYM("setrot")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                int rot;
                RET_IF_NZ(parse_rot(value_tos, &rot));
                frame->rot = rot;
            }else if(y == GET_SYM("mul")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                int mul[4];
                RET_IF_NZ(parse_pos(value_tos, mul));
                fus_geom_pos_mul(frame->pos, mul, false);
            }else if(y == GET_SYM("call")){
                ASSERT_STACK_NONEMPTY(frame, nametable, action_infos);
                RET_IF_NZ(fus_arr_pop_r(frame->stack, &value_tos));
                struct fus_arr_t *new_code;
                RET_IF_NZ(fus_value_scan(value_tos, "a", &new_code));

                int code_type;
                RET_IF_NZ(fus_value_scan(fus_arr_get_first(new_code), "y", &code_type));
                if(code_type == GET_SYM("code")){
                    struct fus_geom_frame_t *new_frame = fus_geom_frame_create(new_code, frame);
                    if(new_frame == NULL)return 1;

                    /* skip the `code at the front */
                    new_frame->code_index++;

                    frame = new_frame;
                    depth++;
                    continue;
                }else if(code_type == GET_SYM("prismel")){
                    RET_IF_NZ(fus_geom_draw_prismel(frame, renderer, new_code));
                }else{ERR_INFO(); fprintf(stderr, "Unrecognized code type: %s\n", fus_nametable_get_name(nametable, code_type)); return 2;}
            /*
            }else if(y == GET_SYM("sq")){
                RET_IF_NZ(fus_geom_draw_sq(frame, renderer));
            }else if(y == GET_SYM("tri")){
                RET_IF_NZ(fus_geom_draw_tri(frame, renderer));
            }else if(y == GET_SYM("diam")){
                RET_IF_NZ(fus_geom_draw_diam(frame, renderer));
            */
            }else{ERR_INFO(); fprintf(stderr, "Unrecognized sym: %s\n", fus_nametable_get_name(nametable, y)); return 2;}
        }else{
            ERR_INFO();
            fprintf(stderr, "Expected sym, got:");
            fus_value_repr(stderr, value, nametable, action_infos, 0);
            fprintf(stderr, "\n");
            return 2;
        }
    }
    return 0;
}

