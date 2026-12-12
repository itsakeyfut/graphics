/*
 * SDL3 API Reference: https://wiki.libsdl.org/SDL3/APIByCategory
 */

#include <SDL3/SDL.h>
#include <SDL3/SDL_render.h>
#include <stdint.h>
#include <stdio.h>

#define WIDTH 320
#define HEIGHT 200

uint32_t framebuffer[WIDTH * HEIGHT];
uint32_t grayishColor = 0x2A2A2A;

void put_pixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;
    framebuffer[WIDTH * y + x] = color;
}

void clear_framebuffer() {
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        framebuffer[i] = grayishColor;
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
        SDL_DestroyWindow(window);
        SDL_DestroyRenderer(renderer);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    _Bool is_running = true;
    uint32_t frame = 0;

    while (is_running) {
        uint64_t start = SDL_GetPerformanceCounter();

        /* Poll the events */
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                is_running = false;
            }
        }

        clear_framebuffer();

        int x = frame % 320;
        int y = HEIGHT / 2;
        put_pixel(x, y, 0x00FF00);

        /* Copy the contents of the framebuffer to the texture */
        SDL_UpdateTexture(texture, nullptr, framebuffer, WIDTH * sizeof(uint32_t));

        /* Display the window and the renderer */
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);

        uint64_t end = SDL_GetPerformanceCounter();

        double elapsed = (double)(end - start) / (double)SDL_GetPerformanceFrequency();
        if (elapsed < target_frame) {
            SDL_Delay((target_frame - elapsed) * 1000.0);
        }

        frame++;
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return EXIT_SUCCESS;
}
