/*
 * SDL3 API Reference: https://wiki.libsdl.org/SDL3/APIByCategory
 */

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "effects/fire.h"
#include "effects/thunder.h"
#include "framebuffer.h"

typedef enum {
    EFFECT_FIRE,
    EFFECT_THUNDER,
} EffectMode;

static void render_frame(EffectMode mode) {
    switch (mode) {
    case EFFECT_FIRE:
        fire_update();
        fire_draw();
        break;
    case EFFECT_THUNDER:
        thunder_update();
        thunder_draw();
        break;
    }
}

int main(void) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    SDL_Event event;

    const double target_frame = 1.0 / 60.0; // 0.016

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s \n", SDL_GetError());
        return EXIT_FAILURE;
    }

    window = SDL_CreateWindow("SDL Framebuffer", WIDTH * 4, HEIGHT * 4, 0);
    if (window == nullptr) {
        fprintf(stderr, "SDL_CreateWindow failed: %s \n", SDL_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s \n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING,
                                WIDTH, HEIGHT);
    if (texture == nullptr) {
        fprintf(stderr, "SDL_CreateTexture failed: %s \n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    _Bool is_running = true;
    EffectMode mode = EFFECT_THUNDER;

    fire_init();
    thunder_init();

    while (is_running) {
        uint64_t start = SDL_GetPerformanceCounter();

        /* Poll the events */
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                is_running = false;
            }
        }

        render_frame(mode);

        /* Copy the contents of the framebuffer to the texture */
        SDL_UpdateTexture(texture, nullptr, framebuffer, WIDTH * sizeof(uint32_t));

        /* Display the window and the renderer */
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);

        uint64_t end = SDL_GetPerformanceCounter();

        double elapsed = (double)(end - start) / (double)SDL_GetPerformanceFrequency();
        if (elapsed < target_frame) {
            SDL_Delay((Uint32)((target_frame - elapsed) * 1000.0));
        }
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return EXIT_SUCCESS;
}
