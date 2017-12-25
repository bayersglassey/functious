
#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "util/util.h"
#include "fus/value.h"
#include "fus/serializer.h"


int parse_color(struct fus_value_t value, SDL_Color *c_ptr){
    RET_IF_NZ(fus_value_scan(value, "'(iii)", &c_ptr->r, &c_ptr->g, &c_ptr->b));
    c_ptr->a = 255;
    return 0;
}

int parse_rect(struct fus_value_t value, SDL_Rect *r_ptr){
    RET_IF_NZ(fus_value_scan(value, "'(iiii)", &r_ptr->x, &r_ptr->y, &r_ptr->w, &r_ptr->h));
    return 0;
}

int test_thing(SDL_Renderer *renderer, const char *code){
    struct fus_nametable_t *nametable;
    struct fus_action_info_t action_infos[FUS_ACTIONS];
    fus_action_infos_init(action_infos);
    nametable = fus_nametable_create();
    struct fus_serializer_t *serializer = fus_serializer_create(action_infos, nametable);
    RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_ARR));

    struct fus_value_t value;

    fus_serializer_load(serializer, code);
    RET_IF_NZ(fus_serializer_serialize(serializer));
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));

    struct fus_arr_t *stack = value.u.a;

    int stack_len = fus_arr_len(stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(stack, i);

        int y;
        struct fus_value_t arg_value;
        RET_IF_NZ(fus_value_scan(value, "'(y*)", &y, &arg_value));

        int setcolor_y = fus_nametable_get_y(nametable, "setcolor", 8);
        int clear_y = fus_nametable_get_y(nametable, "clear", 5);
        int fillrect_y = fus_nametable_get_y(nametable, "fillrect", 8);
        if(y == setcolor_y){
            SDL_Color c;
            RET_IF_NZ(parse_color(arg_value, &c));
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        }else if(y == clear_y){
            SDL_RenderClear(renderer);
        }else if(y == fillrect_y){
            SDL_Rect r;
            RET_IF_NZ(parse_rect(arg_value, &r));
            SDL_RenderFillRect(renderer, &r);
        }else{ERR_INFO(); fprintf(stderr, "Unrecognized sym\n"); return 2;}
    }
    SDL_RenderPresent(renderer);
    SDL_Event event;

    bool loop = true;
    while(loop){
        SDL_PollEvent(&event);
        switch(event.type){
            case SDL_KEYDOWN:
            case SDL_QUIT: loop = false; break;
            default: break;
        }
    }
    return 0;
}

int test_thing2(SDL_Renderer *renderer){
    SDL_Event event;
    bool loop = true;
    while(loop){
        SDL_PollEvent(&event);
        switch(event.type){
            case SDL_QUIT: loop = false; break;
            default: break;
        }
        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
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
            640, 480, SDL_WINDOW_SHOWN);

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
                e = test_thing(renderer, n_args > 1? args[1]: "");
                SDL_DestroyRenderer(renderer);
            }
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }
    fprintf(stderr, "Exiting with code: %i\n", e);
    return e;
}

