#include "fire.h"
#include "framebuffer.h"

#include <stdint.h>
#include <stdlib.h>

#define FIRE_W WIDTH
#define FIRE_H HEIGHT

static uint8_t fire_pixels[FIRE_W * FIRE_H];

static const uint32_t fire_palette[] = {
    0x070707, 0x1F0707, 0x2F0F07, 0x470F07, 0x571707, 0x671F07, 0x771F07, 0x8F2707,
    0x9F2F07, 0xAF3F07, 0xBF4707, 0xC74707, 0xDF4F07, 0xDF5707, 0xDF5707, 0xD75F07,
    0xD75F07, 0xD7670F, 0xCF6F0F, 0xCF770F, 0xCF7F0F, 0xCF8717, 0xC78717, 0xC78F17,
    0xC7971F, 0xBF9F1F, 0xBF9F1F, 0xBFA727, 0xBFA727, 0xBFAF2F, 0xB7AF2F, 0xB7B72F,
    0xB7B737, 0xCFCF6F, 0xDFDF9F, 0xEFEFC7, 0xFFFFFF};
#define FIRE_PALETTE_SIZE (sizeof(fire_palette) / sizeof(fire_palette[0]))

void fire_init(void) {
    for (int i = 0; i < FIRE_W; i++) {
        fire_pixels[(FIRE_H - 1) * FIRE_W + i] = (uint8_t)(FIRE_PALETTE_SIZE - 1);
    }
}

void fire_update(void) {
    for (uint32_t x = 0; x < FIRE_W; x++) {
        for (uint32_t y = 1; y < FIRE_H; y++) {
            uint32_t r = rand() % 4;
            int32_t dst_x = (int32_t)x - (int32_t)r + 1;
            if (dst_x < 0 || dst_x >= FIRE_W)
                continue;

            uint8_t v = fire_pixels[y * FIRE_W + x];
            uint8_t decay = r & 1;
            fire_pixels[(y - 1) * FIRE_W + dst_x] = (v > decay) ? ((uint8_t)(v - decay)) : 0;
        }
    }
}

void fire_draw(void) {
    for (uint32_t y = 0; y < FIRE_H; y++) {
        for (uint32_t x = 0; x < FIRE_W; x++) {
            put_pixel(x, y, fire_palette[fire_pixels[y * FIRE_W + x]]);
        }
    }
}
