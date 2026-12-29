// SPDX-License-Identifier: Apache-2.0
#include "private/app_tower.h"
#include <math.h>
#include <string.h>
#include "../app_math/include/app_math.h"

enum {
    PALE = 0,
    RED = 1,
    RADIUS = APP_TOWER_WIDTH / 2,
    MIDDLE = APP_TOWER_LEFT + RADIUS,
    LIGHT_OFFSET = 34,       /* the brightest column is this far left of the middle */
    WINDOW_HALF_WIDTH = 17,
    WINDOW_RISE = 28,        /* glass above the middle of the band */
    WINDOW_HEIGHT = 54,
    WINDOW_FRAME = 4,
    LEDGE_DROP = 26,         /* gallery floor below the step that begins a floor */
    LEDGE_HEIGHT = 14,
    RAIL_HEIGHT = 36,
    RAIL_POSTS = 15,
};

#define PALE_PAINT 0xF4E9D8U
#define RED_PAINT 0xD93A3AU
#define LAMP 0xFFC247U

static const float WINDOW_TURN = 1.9f;  /* radians from one band's window to the next */
static const float QUARTER = 1.5708f;

void app_tower_paint(app_tower_t *tower, uint32_t sky_top, uint32_t sky_bottom)
{
    /* Mostly night air, so that the stairs in front stay easy to read. */
    const uint32_t air = app_gfx_mix(sky_top, sky_bottom, .55f), shade = app_gfx_mix(sky_top, 0, .25f);
    tower->colors[PALE] = app_gfx_mix(air, PALE_PAINT, .30f);
    tower->colors[RED] = app_gfx_mix(air, RED_PAINT, .42f);
    tower->sky_top = sky_top;
    tower->sky_bottom = sky_bottom;
    for (int x = 0; x < APP_TOWER_WIDTH; ++x) {
        const float side = ((float)x + .5f - RADIUS + LIGHT_OFFSET) / (RADIUS + LIGHT_OFFSET);
        const float light = .25f + .75f * sqrtf(fmaxf(0, 1 - side * side));
        for (int paint = PALE; paint <= RED; ++paint) {
            const uint32_t color = app_gfx_mix(shade, tower->colors[paint], light);
            for (int y = 0; y < 4; ++y) {
                tower->rows[paint][y][x] = app_gfx_dithered(color, x, y);
            }
        }
    }
}

static void draw_window(const app_tower_t *tower, const app_gfx_t *gfx, int band, float y, float shift, bool lit)
{
    const float turn = (float)band * WINDOW_TURN - shift / RADIUS;
    const float side = app_math_sin(turn), front = app_math_sin(turn + QUARTER);
    if (front < .15f) {
        return;  /* behind the tower, or too narrow to see */
    }
    const float x = MIDDLE + side * RADIUS * .93f, half = WINDOW_HALF_WIDTH * front;
    const uint32_t frame = app_gfx_mix(tower->colors[band & 1 ? PALE : RED], tower->sky_top, .45f);
    const uint32_t glass = lit ? app_gfx_mix(LAMP, tower->sky_bottom, .45f) : app_gfx_mix(frame, tower->sky_top, .5f);
    app_gfx_rounded(gfx, x - half - WINDOW_FRAME, y - WINDOW_RISE - WINDOW_FRAME, 2 * (half + WINDOW_FRAME),
                    WINDOW_HEIGHT + 2 * WINDOW_FRAME, half + WINDOW_FRAME, frame, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x - half, y - WINDOW_RISE, 2 * half, WINDOW_HEIGHT, half, glass, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x - 1.5f, y - WINDOW_RISE, 3, WINDOW_HEIGHT, 1, frame, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x - half, y - 3, 2 * half, 3, 1, frame, APP_GFX_OPAQUE);
}

static void draw_gallery(const app_tower_t *tower, const app_gfx_t *gfx, float y)
{
    const uint32_t stone = app_gfx_mix(tower->colors[PALE], 0xFFFFFFU, .22f);
    const float left = APP_TOWER_LEFT - 12, pitch = (APP_TOWER_WIDTH + 21) / (float)(RAIL_POSTS - 1);
    app_gfx_rounded(gfx, left - 2, y - RAIL_HEIGHT, APP_TOWER_WIDTH + 28, 4, 2, stone, 24);
    for (int i = 0; i < RAIL_POSTS; ++i) {
        app_gfx_rounded(gfx, left + pitch * (float)i, y - RAIL_HEIGHT + 2, 3, RAIL_HEIGHT - 2, 1, stone, 20);
    }
    app_gfx_rounded(gfx, APP_TOWER_LEFT, y + LEDGE_HEIGHT - 4, APP_TOWER_WIDTH, 12, 1, tower->sky_top, 14);
    app_gfx_rounded(gfx, APP_TOWER_LEFT - APP_TOWER_LEDGE, y, APP_TOWER_WIDTH + 2 * APP_TOWER_LEDGE, LEDGE_HEIGHT, 4,
                    stone, APP_GFX_OPAQUE);
}

void app_tower_draw(const app_tower_t *tower, const app_gfx_t *gfx, float ground_y, float shift, bool lit)
{
    for (int32_t y = gfx->clip_top; y < gfx->clip_bottom; ++y) {
        const int band = (int)floorf((ground_y - (float)y) / APP_TOWER_BAND_HEIGHT);
        memcpy(gfx->pixels + y * gfx->stride + APP_TOWER_LEFT, tower->rows[band & 1][y & 3], sizeof(tower->rows[0][0]));
    }
    const float bottom = (float)gfx->clip_bottom, margin = WINDOW_HEIGHT;
    const int last = (int)floorf((ground_y + margin) / APP_TOWER_BAND_HEIGHT);
    for (int band = (int)floorf((ground_y - bottom - margin) / APP_TOWER_BAND_HEIGHT); band <= last; ++band) {
        draw_window(tower, gfx, band, ground_y - ((float)band + .5f) * APP_TOWER_BAND_HEIGHT, shift, lit);
    }
    /* Floors are taller than the picture: at most one gallery is in sight. */
    const int floor = (int)floorf((ground_y + 2 * LEDGE_DROP) / APP_TOWER_FLOOR_HEIGHT);
    const float y = ground_y - (float)floor * APP_TOWER_FLOOR_HEIGHT + LEDGE_DROP;
    if (floor > 0 && y - RAIL_HEIGHT < bottom) {
        draw_gallery(tower, gfx, y);
    }
}
