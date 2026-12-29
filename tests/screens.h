// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "app_game_view.h"
#include "player.h"

/* Draws screens for the drawing tests and looks at their pixels. */
enum { W = APP_GAME_VIEW_WIDTH, H = APP_GAME_VIEW_HEIGHT };
#define RGB565(c) (uint16_t)(((c) >> 19 & 31) << 11 | ((c) >> 10 & 63) << 5 | ((c) >> 3 & 31))
#define FLAME RGB565(0xFFC247U)
#define MINT RGB565(0x8FE0B4U)
#define ALARM RGB565(0xE5484DU)
#define WHITE RGB565(WHITE_RGB)
#define WHITE_RGB 0xFFFFFFU
#define INK_RGB 0x0A0F2BU

static uint16_t s_pixels[H][W];
static const char *s_directory;

static inline int count(uint16_t color, int left, int top, int right, int bottom)
{
    int found = 0;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            found += s_pixels[y][x] == color;
        }
    }
    return found;
}

/* Sprite colors go through a small table, so they are only nearly exact. */
static inline int count_flame_like(int left, int top, int right, int bottom)
{
    int found = 0;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            const int red = s_pixels[y][x] >> 11, green = s_pixels[y][x] >> 5 & 63, blue = s_pixels[y][x] & 31;
            found += red > 28 && green > 43 && green < 53 && blue < 12;
        }
    }
    return found;
}

static inline void show(app_game_view_handle_t view, app_game_handle_t game, app_game_view_battery_t battery, const char *name)
{
    app_game_view_set_battery(view, battery);
    app_game_update(game);
    app_game_view_update(view, game, app_game_take_events(game));
    app_game_view_draw(view, &s_pixels[0][0], W);
    if (s_directory) {
        char path[260];
        snprintf(path, sizeof(path), "%s/%s.rgb565", s_directory, name);
        FILE *file = fopen(path, "wb");
        CHECK(file && fwrite(s_pixels, sizeof(s_pixels), 1, file) == 1);
        if (file) {
            fclose(file);
        }
    }
}

static const app_game_view_battery_t NO_BATTERY = {0};

/* Climb to a score, one step per tick, and let the camera settle. */
static inline void climb_to(app_game_view_handle_t view, app_game_handle_t game, uint32_t score)
{
    app_game_snapshot_t state = app_game_read(game);
    for (; state.score < score && state.phase == APP_GAME_PLAYING; state = app_game_read(game)) {
        int32_t here = 0, next = 0;
        (void)app_game_step_column(game, state.score, &here);
        (void)app_game_step_column(game, state.score + 1, &next);
        app_game_press(game, next - here == state.facing ? APP_GAME_BUTTON_CLIMB : APP_GAME_BUTTON_TURN);
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    CHECK(state.score == score && state.phase == APP_GAME_PLAYING);
    for (int i = 0; i < 25; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    char name[32];
    snprintf(name, sizeof(name), "playing_%u", (unsigned)score);
    show(view, game, NO_BATTERY, name);
}
