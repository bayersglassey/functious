
#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "util/util.h"
#include "fus/value.h"
#include "fus/serializer.h"
#include "geom.h"


#define SCW 640
#define SCH 400


int fus_geom_app(SDL_Renderer *renderer, int n_args, char *args[]){
    struct fus_serializer_t *serializer;
    RET_IF_NZ(fus_serializer_argparse(FUS_SERIALIZER_FRAME_TYPE_PAREN, n_args, args, &serializer));

    struct fus_nametable_t *nametable = serializer->nametable;
    struct fus_action_info_t *action_infos = serializer->action_infos;

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));

    // printf("GOT: "); fus_value_repr(stdout, value, nametable, action_infos, 2); printf("\n");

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
