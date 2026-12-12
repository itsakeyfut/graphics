#include "rain.h"
#include "framebuffer.h"

#include <stdint.h>
#include <stdlib.h>

#define DROP_COUNT 300
#define SPLASH_MAX 256
#define LAYER_COUNT 3
#define GROUND_Y (HEIGHT - 12)
#define WIND 0.25f
#define GRAVITY 0.15f

typedef struct {
    float x, y;
    float speed;
    int layer;
} Drop;

typedef struct {
    float x, y;
    float vx, vy;
    int life;
} Splash;

static Drop drops[DROP_COUNT];
static Splash splashes[SPLASH_MAX];

static const float layer_speed[LAYER_COUNT] = {2.0f, 3.5f, 5.5f};
static const int layer_length[LAYER_COUNT] = {3, 5, 8};
static const uint32_t layer_color[LAYER_COUNT] = {0x3A4656, 0x6A7A8E, 0xA8B8CC};

static const uint32_t sky_color = 0x10141C;
static const uint32_t ground_color = 0x1A1F26;
static const uint32_t splash_color = 0x8898AC;

static float randf(void) { return (float)rand() / (float)RAND_MAX; }

static void plot(int x, int y, uint32_t color) {
    if (x < 0 || y < 0)
        return;
    put_pixel((uint32_t)x, (uint32_t)y, color);
}

static void reset_drop(Drop *d, bool anywhere) {
    d->layer = rand() % LAYER_COUNT;
    d->speed = layer_speed[d->layer] * (0.8f + randf() * 0.4f);
    d->x = randf() * (WIDTH + 60) - 60;
    d->y = anywhere ? randf() * GROUND_Y : -randf() * 50;
}

static void spawn_splash(float x, float y) {
    int n = 2 + rand() % 3;
    for (int i = 0; i < SPLASH_MAX && n > 0; i++) {
        Splash *s = &splashes[i];
        if (s->life > 0)
            continue;
        s->x = x;
        s->y = y;
        s->vx = (randf() - 0.5f) * 1.5f;
        s->vy = -(0.8f + randf() * 1.2f);
        s->life = 10 + rand() & 10;
        n--;
    }
}

void rain_init(void) {
    for (int i = 0; i < DROP_COUNT; i++) {
        reset_drop(&drops[i], true);
    }
    for (int i = 0; i < SPLASH_MAX; i++) {
        splashes[i].life = 0;
    }
}

void rain_update(void) {
    for (int i = 0; i < DROP_COUNT; i++) {
        Drop *d = &drops[i];
        d->y += d->speed;
        d->x += d->speed * WIND;

        if (d->y >= GROUND_Y) {
            if (d->layer > 0)
                spawn_splash(d->x, GROUND_Y);
            reset_drop(d, false);
        }
    }

    for (int i = 0; i < SPLASH_MAX; i++) {
        Splash *s = &splashes[i];
        if (s->life <= 0)
            continue;
        s->x += s->vx;
        s->y += s->vy;
        s->vy += GRAVITY;
        s->life--;
        if (s->y > GROUND_Y)
            s->life = 0;
    }
}

void rain_draw(void) {
    clear_framebuffer(sky_color);

    for (int y = GROUND_Y; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            plot(x, y, ground_color);
        }
    }

    for (int i = 0; i < DROP_COUNT; i++) {
        const Drop *d = &drops[i];
        int len = layer_length[d->layer];
        uint32_t color = layer_color[d->layer];
        for (int j = 0; j < len; j++) {
            plot((int)(d->x - (float)j * WIND), (int)d->y - j, color);
        }
    }

    for (int i = 0; i < SPLASH_MAX; i++) {
        const Splash *s = &splashes[i];
        if (s->life > 0)
            plot((int)s->x, (int)s->y, splash_color);
    }
}
