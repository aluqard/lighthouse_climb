// SPDX-License-Identifier: Apache-2.0
/* Playing by touch: which button or row lies under a finger. */
#include "private/app_view.h"

enum {
    KEYS_TOP = 404,  /* the drawn keys, with room for a thumb */
    /* Where the thumbs rest. The whole half above works too, but stays clear to see
     * the way, and tinting it would cost too much time per frame. */
    PAD_MARGIN = 10,
    PAD_TOP = 308,
    PAD_WIDTH = 222,
    PAD_HEIGHT = 162,
    PAD_ALPHA = 6,
    PAD_LIT_ALPHA = 14,
    PAD_ICON_X = 62,  /* from the edge of the screen */
    PAD_ICON_Y = 416,
};

void app_view_touch_pads(const struct app_game_view *view, const app_gfx_t *gfx, bool marked)
{
    for (int i = 0; i < 2; ++i) {
        const uint32_t color = i ? FLAME : MINT;
        const float left = i ? WIDTH - PAD_MARGIN - PAD_WIDTH : PAD_MARGIN;
        app_gfx_rounded(gfx, left, PAD_TOP, PAD_WIDTH, PAD_HEIGHT, 30, color,
                        view->touched[i] ? PAD_LIT_ALPHA : PAD_ALPHA);
        if (marked) {
            const float x = i ? WIDTH - PAD_ICON_X : PAD_ICON_X;
            app_gfx_circle(gfx, x, PAD_ICON_Y, 22, color, APP_GFX_OPAQUE / 2);
            app_gfx_sprite(gfx, i ? ART_KEY_CLIMB : ART_KEY_TURN, x, PAD_ICON_Y, false, APP_GFX_OPAQUE * 3 / 4);
        }
    }
}

static app_game_view_touch_t found(app_game_view_touch_kind_t kind)
{
    return (app_game_view_touch_t) {
        .kind = kind
    };
}

static app_game_view_touch_t side(int32_t x)
{
    return found(x < WIDTH / 2 ? APP_GAME_VIEW_TOUCH_TURN : APP_GAME_VIEW_TOUCH_CLIMB);
}

static app_game_view_touch_t menu_row(int32_t y, int32_t top, int32_t pitch, int32_t rows)
{
    const int32_t row = y < top ? -1 : (y - top) / pitch;
    return row < 0 || row >= rows ? found(APP_GAME_VIEW_TOUCH_NOTHING) : (app_game_view_touch_t) {
        .kind = APP_GAME_VIEW_TOUCH_ROW, .row = (uint8_t)row
    };
}

app_game_view_touch_t app_game_view_touch(app_game_view_handle_t view, int32_t x, int32_t y)
{
    if (!view) {
        return found(APP_GAME_VIEW_TOUCH_NOTHING);
    }
    const app_game_snapshot_t *state = &view->state;
    const bool on_keys = y >= KEYS_TOP;
    if (state->phase == APP_GAME_PLAYING && !state->settings_open) {
        if (!state->paused) {
            view->touched[x >= WIDTH / 2] = TOUCH_TICKS;
            return side(x);
        }
        const bool gives_up = on_keys && x < WIDTH / 2 && challenge_mode(view);
        return found(gives_up ? APP_GAME_VIEW_TOUCH_TURN : APP_GAME_VIEW_TOUCH_RESUME);
    }
    if (on_keys) {
        return side(x);
    }
    if (in_settings(view)) {
        return menu_row(y, ITEM_TOP, ITEM_PITCH, APP_GAME_SETTINGS_ROWS);
    }
    switch (state->phase) {
    case APP_GAME_MODES:
        return menu_row(y, MODE_TOP, MODE_PITCH, APP_GAME_MODE_COUNT + 1);
    case APP_GAME_TARGETS:
        return menu_row(y, TARGET_TOP, TARGET_PITCH, APP_GAME_TARGET_COUNT + 1);
    default:
        return found(APP_GAME_VIEW_TOUCH_NOTHING);
    }
}
