// SPDX-License-Identifier: Apache-2.0
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "app_gfx.h"
#include "check.h"

enum { WIDTH = 480, HEIGHT = 480, GUARD = 64, STRIDE = WIDTH + 2 * GUARD, ROWS = HEIGHT + 2 * GUARD };
#define CANARY 0x1234U
#define WHITE 0xFFFFU

static uint16_t s_memory[ROWS][STRIDE];

static app_gfx_t surface(uint16_t fill)
{
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < STRIDE; ++x) {
            const bool inside = y >= GUARD && y < GUARD + HEIGHT && x >= GUARD && x < GUARD + WIDTH;
            s_memory[y][x] = inside ? fill : CANARY;
        }
    }
    return (app_gfx_t) {
        &s_memory[GUARD][GUARD], STRIDE, WIDTH, 0, HEIGHT, ART_KOREAN
    };
}

static uint16_t at(int x, int y)
{
    return s_memory[GUARD + y][GUARD + x];
}

static int damaged_guard(void)
{
    int damaged = 0;
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < STRIDE; ++x) {
            const bool inside = y >= GUARD && y < GUARD + HEIGHT && x >= GUARD && x < GUARD + WIDTH;
            damaged += !inside && s_memory[y][x] != CANARY;
        }
    }
    return damaged;
}

static int changed_pixels(uint16_t fill)
{
    int changed = 0;
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            changed += at(x, y) != fill;
        }
    }
    return changed;
}

static float roll(void)
{
    return (float)(rand() % 9000) / 10.0f - 210.0f;
}

static void nothing_escapes_the_surface(void)
{
    app_gfx_t gfx = surface(0);
    float top[WIDTH];
    srand(3);
    for (int i = 0; i < 4000; ++i) {
        const float x = roll(), y = roll();
        const art_sprite_id_t sprite = (art_sprite_id_t)(rand() % ART_SPRITE_COUNT);
        app_gfx_sprite(&gfx, sprite, x, y, i & 1, 1U + (uint32_t)(rand() % APP_GFX_OPAQUE));
        app_gfx_circle(&gfx, x, y, roll() / 8, 0xFF8800, 20);
        app_gfx_rounded(&gfx, x, y, roll(), roll(), 14, 0x00FF88, 32);
        app_gfx_text(&gfx, (art_font_id_t)(rand() % ART_FONT_COUNT), "0123456789", x, y,
                     (app_gfx_align_t)(i & 1), 0xFFFFFF, 32);
        if (i % 100 == 0) {
            app_gfx_glow(&gfx, x, y, 120, 0xFFC247, 1);
            app_gfx_gradient(&gfx, (int32_t)x, (int32_t)y, 0x112233, 0x445566);
            for (int column = 0; column < WIDTH; ++column) {
                top[column] = roll();
            }
            app_gfx_terrain(&gfx, top, (int32_t)roll(), 0x0E6E7C);
        }
    }
    CHECK(damaged_guard() == 0);
}

static void rows_outside_the_clip_stay_untouched(void)
{
    app_gfx_t gfx = surface(0);
    gfx.clip_top = 100;
    gfx.clip_bottom = 101;
    float top[WIDTH] = {0};
    app_gfx_gradient(&gfx, 0, HEIGHT, 0xFFFFFF, 0xFFFFFF);
    app_gfx_terrain(&gfx, top, HEIGHT, 0xFFFFFF);
    app_gfx_rounded(&gfx, 0, 0, 480, 480, 20, 0xFFFFFF, 32);
    app_gfx_circle(&gfx, 240, 100, 60, 0xFFFFFF, 32);
    app_gfx_glow(&gfx, 240, 100, 60, 0xFFFFFF, 1);
    app_gfx_sprite(&gfx, ART_WICK_TITLE, 240, 140, false, 32);
    app_gfx_text(&gfx, ART_FONT_GIANT, "888", 240, 100, APP_GFX_CENTER, 0xFFFFFF, 32);
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; x += 7) {
            if (y != 100) {
                CHECK(at(x, y) == 0);
            }
        }
    }
    CHECK(changed_pixels(0) == WIDTH);
}

static void shapes_are_solid_inside_and_soft_at_the_edge(void)
{
    app_gfx_t gfx = surface(0);
    app_gfx_circle(&gfx, 100.5f, 100.5f, 20, 0xFFFFFF, 32);
    CHECK(at(100, 100) == WHITE && at(100, 85) == WHITE);
    CHECK(at(100, 75) == 0 && at(82, 82) == 0);
    const int changed = changed_pixels(0);
    CHECK(changed > 1256 && changed < 1420); /* area 1257 plus its soft rim */

    gfx = surface(0);
    app_gfx_rounded(&gfx, 50, 60, 100, 40, 10, 0xFFFFFF, 32);
    CHECK(at(50, 80) == WHITE && at(149, 80) == WHITE && at(49, 80) == 0 && at(150, 80) == 0);
    CHECK(at(100, 60) == WHITE && at(100, 99) == WHITE && at(100, 59) == 0 && at(100, 100) == 0);
    CHECK(at(50, 60) == 0 && at(149, 99) == 0);
}

static void terrain_fills_to_the_bottom_row(void)
{
    app_gfx_t gfx = surface(0);
    float top[WIDTH];
    for (int x = 0; x < WIDTH; ++x) {
        top[x] = 200.5f;
    }
    app_gfx_terrain(&gfx, top, 300, 0xFFFFFF);
    CHECK(at(0, 199) == 0 && at(0, 200) != 0 && at(0, 200) != WHITE);
    CHECK(at(0, 201) == WHITE && at(479, 299) == WHITE && at(479, 300) == 0);
}

static void sprites_mirror_around_the_anchor(void)
{
    static uint16_t plain[HEIGHT][WIDTH];
    app_gfx_t gfx = surface(0);
    app_gfx_sprite(&gfx, ART_WICK, 240, 200, false, 32);
    CHECK(changed_pixels(0) > 1000);
    for (int y = 0; y < HEIGHT; ++y) {
        memcpy(plain[y], &s_memory[GUARD + y][GUARD], sizeof(plain[y]));
    }
    gfx = surface(0);
    app_gfx_sprite(&gfx, ART_WICK, 240, 200, true, 32);
    int different = 0;
    for (int y = 0; y < HEIGHT; ++y) {
        for (int offset = 0; offset < 100; ++offset) {
            different += plain[y][240 + offset] != at(239 - offset, y);
        }
    }
    CHECK(different == 0);
}

static void zero_alpha_draws_nothing(void)
{
    app_gfx_t gfx = surface(0x5555);
    app_gfx_sprite(&gfx, ART_WICK, 240, 200, false, 0);
    app_gfx_text(&gfx, ART_FONT_GIANT, "8", 240, 200, APP_GFX_CENTER, 0xFFFFFF, 0);
    app_gfx_circle(&gfx, 240, 200, 30, 0xFFFFFF, 0);
    app_gfx_glow(&gfx, 240, 200, 30, 0xFFFFFF, 0);
    CHECK(changed_pixels(0x5555) == 0);
}

/* Average of one channel over 8x8 pixels, which evens out the dither pattern. */
static float average_near(int x, int y, int shift, int levels)
{
    float sum = 0;
    for (int row = y - 4; row < y + 4; ++row) {
        for (int column = x - 4; column < x + 4; ++column) {
            sum += (float)(at(column, row) >> shift & levels) / (float)levels;
        }
    }
    return sum / 64;
}

static void glow_fades_smoothly_and_keeps_its_hue(void)
{
    enum { X = 240, Y = 240, RADIUS = 160 };
    /* Night blue below, flame above: red and green rise while blue falls. */
    static const struct {
        int shift, levels, below, above;
    } CHANNELS[] = {{11, 31, 5, 31}, {5, 63, 15, 49}, {0, 31, 16, 8}};
    const app_gfx_t gfx = surface(5U << 11 | 15U << 5 | 16U);
    app_gfx_glow(&gfx, X, Y, RADIUS, 0xFFC747, .8f);
    for (int distance = 0; distance < RADIUS - 4; distance += 4) {
        const float rest = 1 - (float)(distance * distance) / (RADIUS * RADIUS);
        const float weight = .8f * rest * rest * rest;
        for (int i = 0; i < 3; ++i) {
            const float below = (float)CHANNELS[i].below, above = (float)CHANNELS[i].above;
            const float expected = (below + (above - below) * weight) / (float)CHANNELS[i].levels;
            const float drawn = average_near(X, Y - distance, CHANNELS[i].shift, CHANNELS[i].levels);
            CHECK(fabsf(drawn - expected) < .012f);
        }
    }
    CHECK(at(X, Y - RADIUS - 1) == (5U << 11 | 15U << 5 | 16U));
}

int main(void)
{
    nothing_escapes_the_surface();
    rows_outside_the_clip_stay_untouched();
    shapes_are_solid_inside_and_soft_at_the_edge();
    terrain_fills_to_the_bottom_row();
    sprites_mirror_around_the_anchor();
    zero_alpha_draws_nothing();
    glow_fades_smoothly_and_keeps_its_hue();
    return check_report("drawing");
}
