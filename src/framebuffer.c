#include "framebuffer.h"
#include <stdint.h>

uint32_t framebuffer[WIDTH * HEIGHT];

void put_pixel(uint32_t x, uint32_t y, uint32_t color) {
    if (x >= WIDTH || y >= HEIGHT)
        return;
    framebuffer[WIDTH * y + x] = color;
}

void clear_framebuffer(uint32_t color) {
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        framebuffer[i] = color;
    }
}
