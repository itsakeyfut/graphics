#include <SDL3/SDL.h>
#include <stdio.h>

int main(void) {
    SDL_Init(SDL_INIT_VIDEO);
    printf("Hello, world!");
    return EXIT_SUCCESS;
}
