// SPDX-License-Identifier: Apache-2.0
#include <string.h>
#include "app_tower.h"
#include "check.h"

enum { W = 480, H = 480, RIGHT = APP_TOWER_LEFT + APP_TOWER_WIDTH };

static uint16_t s_pixels[H][W], s_other[H][W];
static app_tower_t s_tower;

static void draw(uint16_t target[H][W], uint16_t fill, float ground_y, float shift, bool lit)
{
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            target[y][x] = fill;
        }
    }
    const app_gfx_t gfx = {&target[0][0], W, W, 0, H, ART_KOREAN};
    app_tower_draw(&s_tower, &gfx, ground_y, shift, lit);
}

static void fills_its_columns_and_nothing_else(void)
{
    static const float GROUNDS[] = {326, 700.25f, 1874, 2011.5f, 123456.5f};
    for (size_t i = 0; i < sizeof(GROUNDS) / sizeof(GROUNDS[0]); ++i) {
        draw(s_pixels, 0x0000, GROUNDS[i], 37, true);
        draw(s_other, 0xFFFF, GROUNDS[i], 37, true);
        int uncovered = 0, outside = 0;
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                if (x >= APP_TOWER_LEFT && x < RIGHT) {
                    uncovered += s_pixels[y][x] != s_other[y][x];
                } else if (x < APP_TOWER_LEFT - APP_TOWER_LEDGE || x >= RIGHT + APP_TOWER_LEDGE) {
                    outside += s_pixels[y][x] != 0x0000 || s_other[y][x] != 0xFFFF;
                }
            }
        }
        CHECK(uncovered == 0 && outside == 0);
    }
}

/* How much redder than blue a row of the tower is, on average. */
static int warmth(int y)
{
    int sum = 0;
    for (int x = APP_TOWER_LEFT; x < RIGHT; ++x) {
        sum += (s_pixels[y][x] >> 11) - (s_pixels[y][x] & 31);
    }
    return sum / APP_TOWER_WIDTH;
}

static void bands_alternate_and_scroll(void)
{
    /* The lowest band ends 340 pixels above the ground. */
    for (int edge = 60; edge <= 420; edge += 90) {
        draw(s_pixels, 0, (float)(edge + APP_TOWER_BAND_HEIGHT), 0, true);
        CHECK(warmth(edge - 4) > warmth(edge + 4) + 4);
        CHECK(warmth(edge - 4) == warmth(edge - 20) && warmth(edge + 4) == warmth(edge + 20));
        draw(s_pixels, 0, (float)(edge + 2 * APP_TOWER_BAND_HEIGHT), 0, true);
        CHECK(warmth(edge + 4) > warmth(edge - 4) + 4);
    }
}

static bool ledge_at(int y)
{
    return s_pixels[y][APP_TOWER_LEFT - 8] != 0 && s_pixels[y][RIGHT + 8] != 0;
}

static void every_floor_has_a_gallery(void)
{
    for (int floor = 1; floor <= 3; ++floor) {
        draw(s_pixels, 0, 200.0f + (float)(floor * APP_TOWER_FLOOR_HEIGHT), 0, true);
        int ledges = 0;
        for (int y = 0; y < H; ++y) {
            ledges += ledge_at(y);
        }
        CHECK(ledge_at(232) && ledges >= 14 && ledges < 24);
    }
    draw(s_pixels, 0, 200, 0, true);  /* the foot of the tower has none */
    int ledges = 0;
    for (int y = 0; y < H; ++y) {
        ledges += ledge_at(y);
    }
    CHECK(ledges == 0);
}

/* Mean column of the window glass: the pixels that change with the light. */
static int glass(float shift, int *out_count)
{
    draw(s_pixels, 0, 410, shift, true);
    draw(s_other, 0, 410, shift, false);
    long sum = 0;
    int found = 0;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (s_pixels[y][x] != s_other[y][x]) {
                sum += x;
                ++found;
            }
        }
    }
    *out_count = found;
    return found ? (int)(sum / found) : -1;
}

static void windows_travel_around(void)
{
    int front = 0, side = 0, back = 0;
    const int middle = glass(0, &front);
    CHECK(front > 1000 && middle >= 237 && middle <= 242);
    const int left = glass(130, &side);
    CHECK(side > 300 && side < front && left > APP_TOWER_LEFT && left < middle - 60);
    CHECK(glass(-130, &side) > middle + 60);
    (void)glass(500, &back);
    CHECK(back == 0);
}

int main(void)
{
    app_tower_paint(&s_tower, 0x0B1238, 0x2C3F86);
    fills_its_columns_and_nothing_else();
    bands_alternate_and_scroll();
    every_floor_has_a_gallery();
    windows_travel_around();
    return check_report("lighthouse");
}
