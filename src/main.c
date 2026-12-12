/*
 * SDL3 API Reference: https://wiki.libsdl.org/SDL3/APIByCategory
 */

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "effects/fire.h"
#include "effects/rain.h"
#include "effects/thunder.h"
#include "effects/vhs.h"
#include "framebuffer.h"

typedef enum {
    EFFECT_FIRE,
    EFFECT_THUNDER,
    EFFECT_RAIN,
    EFFECT_VHS,
} EffectMode;

static bool init_effect(EffectMode mode) {
    switch (mode) {
    case EFFECT_FIRE:
        fire_init();
        return true;
    case EFFECT_THUNDER:
        thunder_init();
        return true;
    case EFFECT_RAIN:
        rain_init();
        return true;
    case EFFECT_VHS:
        return vhs_init("assets/hokkaido.png");
    }
    return false;
}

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
    case EFFECT_RAIN:
        rain_update();
        rain_draw();
        break;
    case EFFECT_VHS:
        vhs_update();
        vhs_draw();
        break;
    }
}

typedef struct {
    const char *name;
    EffectMode mode;
} EffectEntry;

static const EffectEntry effects[] = {
    {"fire", EFFECT_FIRE},
    {"thunder", EFFECT_THUNDER},
    {"rain", EFFECT_RAIN},
    {"vhs", EFFECT_VHS},
};
#define EFFECT_COUNT (sizeof(effects) / sizeof(effects[0]))

static bool parse_mode(const char *name, EffectMode *out) {
    for (size_t i = 0; i < EFFECT_COUNT; i++) {
        if (strcmp(name, effects[i].name) == 0) {
            *out = effects[i].mode;
            return true;
        }
    }
    return false;
}

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s [mode]\n modes:", prog);
    for (size_t i = 0; i < EFFECT_COUNT; i++) {
        fprintf(stderr, " %s", effects[i].name);
    }
    fprintf(stderr, "\n");
}

int main(int argc, char *argv[]) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    SDL_Event event;

    EffectMode mode = EFFECT_FIRE;
    if (argc > 2 || (argc == 2 && !parse_mode(argv[1], &mode))) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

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

    if (!init_effect(mode)) {
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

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
