// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include <stdio.h>
#include "private/app_view.h"

const text_t APP_VIEW_TEXTS[TEXT_COUNT] = {
#define APP_TEXT(name, font, ...) {font, {__VA_ARGS__}},
#include "private/app_texts.h"
#undef APP_TEXT
};

const char *app_view_words(const app_gfx_t *gfx, int text)
{
    return APP_VIEW_TEXTS[text].words[gfx->language];
}

void app_view_text(const app_gfx_t *gfx, int text, float x, float y, uint32_t color, uint32_t alpha)
{
    app_gfx_text(gfx, APP_VIEW_TEXTS[text].font, app_view_words(gfx, text), x, y, APP_GFX_CENTER, color, alpha);
}

void app_view_text_left(const app_gfx_t *gfx, int text, float x, float y, uint32_t color)
{
    app_gfx_text(gfx, APP_VIEW_TEXTS[text].font, app_view_words(gfx, text), x, y, APP_GFX_LEFT, color, APP_GFX_OPAQUE);
}

/* One rolling wave, -0.75..1.25 upwards: narrow crests and wide, flat troughs
 * like real swell, where a plain sine looks like a ripple. */
static float roll(float angle)
{
    return app_math_sin(angle) - .25f * app_math_sin(2 * angle + 1.5708f);
}

void app_view_sea(struct app_game_view *view, const app_gfx_t *gfx, float level, float swell)
{
    if (level - SEA_CREST * swell > HEIGHT) {
        return;
    }
    const palette_t *palette = &APP_VIEW_PALETTES[view->palette];
    const float t = seconds(view);
    float lowest_sea = 0, lowest_deep = 0;
    for (int x = 0; x < WIDTH; ++x) {
        const float at = (float)x;
        /* A broad swell runs right, a shorter one overtakes it; the far layer
         * below moves slower. Foam gathers on the crests. */
        const float broad = roll(at / 68 - t * 1.15f), minor = roll(at / 29 - t * 1.9f + 1);
        const float height = (broad * 8.5f + minor * 2.2f) * swell;
        view->foam_line[x] = level - height;
        view->sea_line[x] = level - height + 6 + 3 * unit(broad);
        view->deep_line[x] = level + 38 - roll(at / 92 - t * .7f + 2) * 9;
        lowest_sea = fmaxf(lowest_sea, view->sea_line[x]);
        lowest_deep = fmaxf(lowest_deep, view->deep_line[x]);
    }
    app_gfx_terrain(gfx, view->foam_line, (int32_t)lowest_sea + 1, palette->foam);
    app_gfx_terrain(gfx, view->sea_line, (int32_t)lowest_deep + 1, palette->sea);
    app_gfx_terrain(gfx, view->deep_line, HEIGHT, palette->deep);
}

void app_view_key(const app_gfx_t *gfx, bool turn, float y, art_sprite_id_t icon, int text)
{
    const float x = turn ? 118 : 362, key_x = turn ? x - 52 : x + 52;
    app_gfx_rounded(gfx, x - 78, y - 24, 156, 48, 24, INK, APP_GFX_OPAQUE);
    app_gfx_circle(gfx, key_x, y, 17, turn ? MINT : FLAME, APP_GFX_OPAQUE);
    app_gfx_sprite(gfx, icon, key_x, y, false, APP_GFX_OPAQUE);
    app_view_text(gfx, text, turn ? x + 14 : x - 14, y, WHITE, APP_GFX_OPAQUE);
}

void app_view_key_hint(const app_gfx_t *gfx, bool turn, float y, int text)
{
    app_view_key(gfx, turn, y, turn ? ART_KEY_TURN : ART_KEY_CLIMB, text);
}

void app_view_battery(const struct app_game_view *view, const app_gfx_t *gfx, float right, float y)
{
    const app_game_view_battery_t *battery = &view->battery;
    if (!battery->known) {
        return;
    }
    const uint32_t color = battery->charging ? MINT : (battery->percent <= BATTERY_LOW ? ALARM : WHITE);
    char text[8];
    snprintf(text, sizeof(text), "%u%%", battery->percent);
    app_gfx_text(gfx, ART_FONT_LABEL, text, right, y, APP_GFX_RIGHT, color, APP_GFX_OPAQUE);
    const float x = right - (float)app_gfx_text_width(gfx, ART_FONT_LABEL, text) - 48;
    app_gfx_rounded(gfx, x, y - 9, 34, 18, 5, color, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x + 2, y - 7, 30, 14, 3, INK, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x + 35, y - 4, 4, 8, 1.5f, color, APP_GFX_OPAQUE);
    app_gfx_rounded(gfx, x + 4, y - 5, fmaxf(3, 26 * unit(battery->percent / 100.0f)), 10, 1.5f, color,
                    APP_GFX_OPAQUE);
    if (battery->charging) {
        app_gfx_sprite(gfx, ART_BOLT, x - 12, y, false, APP_GFX_OPAQUE);
    }
}

void app_view_lantern_light(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y, float radius,
                            float strength)
{
    const float t = seconds(view);
    const float flicker = app_math_sin(t * 7) * .025f + app_math_sin(t * 17) * .015f;
    app_gfx_glow(gfx, x, y, radius * (1 + flicker), FLAME, strength);
}

void app_view_row(const app_gfx_t *gfx, float top, float height, bool selected)
{
    if (selected) {
        app_gfx_rounded(gfx, 24, top, 432, height, 18, FLAME, APP_GFX_OPAQUE);
    }
    app_gfx_rounded(gfx, 27, top + 3, 426, height - 6, 15, ROW, APP_GFX_OPAQUE);
}

void app_view_notice(const app_gfx_t *gfx, int text, float width, uint32_t box, uint32_t color, uint32_t alpha)
{
    app_gfx_rounded(gfx, WIDTH / 2 - width / 2, 80, width, 32, 16, box, alpha);
    app_view_text(gfx, text, WIDTH / 2, 96, color, APP_GFX_OPAQUE);
}
