
#include <stdio.h>
#include <stdbool.h>
#include <SDL2/SDL.h>

#include "util/util.h"
#include "fus/vm.h"
#include "fus/arr.h"


int parse_color(struct fus_value_t value, SDL_Color *c_ptr){
    int ii[3];
    if(value.type != FUS_TYPE_ARR){fprintf(stderr, "%s: %i: Expected arr\n", __func__, __LINE__); return 2;}
    for(int i = 0; i < 3; i++){
        if(fus_arr_get(value.u.a, i).type != FUS_TYPE_INT){fprintf(stderr, "%s: %i: Expected int\n", __func__, __LINE__); return 2;}
        ii[i] = fus_arr_get(value.u.a, i).u.i;
    }
    c_ptr->r = ii[0];
    c_ptr->g = ii[1];
    c_ptr->b = ii[2];
    c_ptr->a = 255;
    return 0;
}

int parse_rect(struct fus_value_t value, SDL_Rect *r_ptr){
    int ii[4];
    if(value.type != FUS_TYPE_ARR){fprintf(stderr, "%s: %i: Expected arr\n", __func__, __LINE__); return 2;}
    for(int i = 0; i < 4; i++){
        if(fus_arr_get(value.u.a, i).type != FUS_TYPE_INT){fprintf(stderr, "%s: %i: Expected int\n", __func__, __LINE__); return 2;}
        ii[i] = fus_arr_get(value.u.a, i).u.i;
    }
    r_ptr->x = ii[0];
    r_ptr->y = ii[1];
    r_ptr->w = ii[2];
    r_ptr->h = ii[3];
    return 0;
}

int test_thing(SDL_Renderer *renderer, const char *code){
    struct fus_vm_t *vm = fus_vm_create();
    RET_IF_NZ(fus_vm_exec(vm,
        "'(0 0 0) =black "
        "'(255 255 255) =white "
        "'(255 0 0) =red "
        "'(0 0 255) =blue "
        "'(`clear 0) =clear "
        "[=c '(`setcolor c)] =setcolor "
        "[=r '(`fillrect r)] =fillrect"
    ));
    RET_IF_NZ(fus_vm_exec(vm, code));
    struct fus_arr_t *stack = vm->runtime->frame->stack;
    int stack_len = fus_arr_len(stack);
    for(int i = 0; i < stack_len; i++){
        struct fus_value_t value = fus_arr_get(stack, i);
        if(value.type != FUS_TYPE_ARR){fprintf(stderr, "%s: %i: Expected arr\n", __func__, __LINE__); return 2;}
        if(fus_arr_len(value.u.a) != 2){fprintf(stderr, "%s: %i: Expected arr len == 2\n", __func__, __LINE__); return 2;}
        if(fus_arr_get(value.u.a, 0).type != FUS_TYPE_SYM){fprintf(stderr, "%s: %i: Expected sym\n", __func__, __LINE__); return 2;}
        int y = fus_arr_get(value.u.a, 0).u.y;
        int setcolor_y = fus_nametable_get_y(vm->nametable, "setcolor", 8);
        int clear_y = fus_nametable_get_y(vm->nametable, "clear", 5);
        int fillrect_y = fus_nametable_get_y(vm->nametable, "fillrect", 8);
        if(y == setcolor_y){
            SDL_Color c;
            RET_IF_NZ(parse_color(fus_arr_get(value.u.a, 1), &c));
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        }else if(y == clear_y){
            SDL_RenderClear(renderer);
        }else if(y == fillrect_y){
            SDL_Rect r;
            RET_IF_NZ(parse_rect(fus_arr_get(value.u.a, 1), &r));
            SDL_RenderFillRect(renderer, &r);
        }else{fprintf(stderr, "%s: %i: Unrecognized sym\n", __func__, __LINE__);}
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

