#include "vhs.h"
#include "framebuffer.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_rect.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

static uint32_t source[WIDTH * HEIGHT];

#define VHS_FADE 64
#define VHS_NOISE 12
#define VHS_SCANLINE 180
#define VHS_SHIFT 2
#define VHS_BLEED 6
#define VHS_WOBBLE 1.0f
#define VHS_BAND_HEIGHT 14
#define VHS_BAND_SPEED 1
#define VHS_BAND_SHIFT 6
#define VHS_BAND_NOISE 60
#define VHS_HEAD_SWITCH 5
#define VHS_PI 3.14159265f

static uint32_t frame;
static int row_shift[HEIGHT];
static int row_noise[HEIGHT];

typedef struct {
    int r, g, b;
} RGB;

static int clamp_x(int x) { return x < 0 ? 0 : (x >= WIDTH ? WIDTH - 1 : x); }

static int luma_of(RGB c) { return (c.r * 77 + c.g * 150 + c.b * 29) >> 8; }

static RGB fetch(int x, int y) {
    const uint32_t *row = &source[y * WIDTH];
    RGB c;
    c.r = (row[clamp_x(x + VHS_SHIFT)] >> 16) & 0xFF;
    c.g = (row[clamp_x(x)] >> 8) & 0xFF;
    c.b = row[clamp_x(x - VHS_SHIFT)] & 0xFF;
    return c;
}

static RGB bleed(int x, int y) {
    int y_center = luma_of(fetch(x, y));

    int sum_cr = 0;
    int sum_cb = 0;
    for (int k = 0; k < VHS_BLEED; k++) {
        RGB s = fetch(x - k, y);
        int ly = luma_of(s);
        sum_cr += s.r - ly;
        sum_cb += s.b - ly;
    }

    RGB out;
    out.r = y_center + sum_cr / VHS_BLEED;
    out.b = y_center + sum_cb / VHS_BLEED;
    out.g = (y_center * 256 - out.r * 77 - out.b * 29) / 150;
    return out;
}

static int clamp255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

static uint32_t pack_rgb(int r, int g, int b) {
    return ((uint32_t)clamp255(r) << 16) | ((uint32_t)clamp255(g) << 8) | (uint32_t)clamp255(b);
}

bool vhs_init(const char *path) {
    SDL_Surface *loaded = SDL_LoadPNG(path);
    if (loaded == nullptr) {
        SDL_Log("SDL_LoadPNG failed (%s): %s", path, SDL_GetError());
        return false;
    }

    SDL_Surface *scaled = SDL_CreateSurface(WIDTH, HEIGHT, SDL_PIXELFORMAT_XRGB8888);
    if (scaled == nullptr) {
        SDL_Log("SDL_CreateSurface failed: %s", SDL_GetError());
        SDL_DestroySurface(loaded);
        return false;
    }

    int crop_h = loaded->w * HEIGHT / WIDTH;
    SDL_Rect src_rect = {0, (loaded->h - crop_h) * 3 / 4, loaded->w, crop_h};

    bool ok = SDL_BlitSurfaceScaled(loaded, &src_rect, scaled, nullptr, SDL_SCALEMODE_LINEAR);
    if (ok) {
        for (int y = 0; y < HEIGHT; y++) {
            const uint32_t *row =
                (const uint32_t *)((const uint8_t *)scaled->pixels + y * scaled->pitch);
            for (int x = 0; x < WIDTH; x++) {
                source[y * WIDTH + x] = row[x];
            }
        }
    } else {
        SDL_Log("SDL_BlitSurfaceScaled failed: %s", SDL_GetError());
    }

    SDL_DestroySurface(scaled);
    SDL_DestroySurface(loaded);
    return ok;
}

void vhs_update(void) {
    frame++;

    int band_top = (int)((frame * VHS_BAND_SPEED) % (HEIGHT * 2)) - VHS_BAND_HEIGHT;

    for (int y = 0; y < HEIGHT; y++) {
        float wobble = sinf((float)y * 0.05f + (float)frame * 0.07f) * VHS_WOBBLE;
        int shift = (int)lroundf(wobble);
        int noise = 0;

        int d = y - band_top;
        if (d >= 0 && d < VHS_BAND_HEIGHT) {
            float k = sinf((float)d / (float)VHS_BAND_HEIGHT * VHS_PI);
            int jitter = rand() % (VHS_BAND_SHIFT * 2 + 1) - VHS_BAND_SHIFT;
            shift += (int)(k * (float)jitter);
            noise = (int)(k * (float)VHS_BAND_NOISE);
        }

        if (y >= HEIGHT - VHS_HEAD_SWITCH) {
            shift += 4 + rand() % 4;
            noise = VHS_BAND_NOISE / 2;
        }

        row_shift[y] = shift;
        row_noise[y] = noise;
    }
}

void vhs_draw(void) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            RGB c = bleed(x - row_shift[y], y);
            int r = c.r;
            int g = c.g;
            int b = c.b;

            int luma = (r * 77 + g * 150 + b * 29) >> 8;
            r += (luma - r) * VHS_FADE / 256;
            g += (luma - g) * VHS_FADE / 256;
            b += (luma - b) * VHS_FADE / 256;

            int amp = VHS_NOISE + row_noise[y];
            int n = rand() % (amp * 2 + 1) - amp;
            if (row_noise[y] > 0 && rand() % 64 == 0)
                n += 120;
            r += n;
            g += n;
            b += n;

            if (y & 1) {
                r = r * VHS_SCANLINE / 256;
                g = g * VHS_SCANLINE / 256;
                b = b * VHS_SCANLINE / 256;
            }

            framebuffer[y * WIDTH + x] = pack_rgb(r, g, b);
        }
    }
}
