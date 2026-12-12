#include "thunder.h"
#include "framebuffer.h"

#include <stdint.h>
#include <stdlib.h>

#define THUNDER_W WIDTH
#define THUNDER_H HEIGHT

static uint8_t thunder_pixels[THUNDER_W * THUNDER_H];

static const uint32_t thunder_palette[] = {0x0B0B1A, 0x141432, 0x1E1E4A, 0x2A2A66, 0x3A3A82,
                                           0x4C4C9E, 0x6060B8, 0x7878D0, 0x9090E0, 0xA8A8EC,
                                           0xC0C0F4, 0xD4D4F8, 0xE6E6FC, 0xF4F4FF, 0xFFFFFF};
#define THUNDER_PALETTE_SIZE (sizeof(thunder_palette) / sizeof(thunder_palette[0]))
#define THUNDER_MAX ((uint8_t)(THUNDER_PALETTE_SIZE - 1))

static int next_strike;
static uint8_t flash;

static void light(int x, int y, uint8_t v) {
    if (x < 0 || x >= THUNDER_W || y < 0 || y >= THUNDER_H)
        return;
    uint8_t *p = &thunder_pixels[y * THUNDER_W + x];
    if (*p < v)
        *p = v;
}

static void bolt(int x, int y, int length, uint8_t brightness, int depth) {
    int dx = 0;
    int seg = 0;

    for (int i = 0; i < length && y < THUNDER_H; i++, y++) {
        if (seg-- <= 0) {
            dx = rand() % 3 - 1;
            seg = 3 + rand() % 8;
        }
        x += dx;

        light(x, y, brightness);
        light(x - 1, y, (uint8_t)(brightness / 2));
        light(x + 1, y, (uint8_t)(brightness / 2));

        if (depth < 2 && rand() % 40 == 0) {
            bolt(x, y, (length - i) / 3, (uint8_t)(brightness * 2 / 3), depth + 1);
        }
    }
}

void thunder_init(void) {
    for (int i = 0; i < THUNDER_W * THUNDER_H; i++) {
        thunder_pixels[i] = 0;
    }
    next_strike = 30;
    flash = 0;
}

void thunder_update(void) {
    for (int i = 0; i < THUNDER_W * THUNDER_H; i++) {
        if (thunder_pixels[i] > 0)
            thunder_pixels[i]--;
    }
    if (flash > 0)
        flash--;

    if (--next_strike <= 0) {
        int start_x = 40 + rand() % (THUNDER_W - 80);
        bolt(start_x, 0, THUNDER_H, THUNDER_MAX, 0);
        flash = 6;
        next_strike = 30 + rand() % 120;
    }
}

void thunder_draw(void) {
    for (uint32_t y = 0; y < THUNDER_H; y++) {
        for (uint32_t x = 0; x < THUNDER_W; x++) {
            uint8_t v = thunder_pixels[y * THUNDER_W + x];
            if (v < flash)
                v = flash;
            put_pixel(x, y, thunder_palette[v]);
        }
    }
}
