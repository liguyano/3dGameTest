#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "game.h"

int main(int,char**){
    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Log("%s",SDL_GetError());
        return 1;
    }
    const int result=runGame();
    SDL_Quit();
    return result;
}
