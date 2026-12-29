// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include "private/app_view.h"

static const float TWO_PI = 6.2831853f;
static const float LOW_LIGHT = .25f;   /* the gauge turns red */
static const float FAINT = .10f;       /* steps never vanish completely */
static const float SWEEP = 330;        /* pixels the light of a candle travels */

/* Progress of the candle effect, 0..1; 1 = none. */
static float burst(const struct app_game_view *view)
{
    return 1 - (float)view->burst / BURST_TICKS;
}

float app_view_seen(const struct app_game_view *view, float distance)
{
    if (!lantern_mode(view) || (view->burst && distance < burst(view) * SWEEP)) {
        return 1;
    }
    const float reach = 70 + 330 * view->light;
    return FAINT + (1 - FAINT) * unit((reach - distance) / 90);
}

bool app_view_flashes(const struct app_game_view *view, float distance)
{
    return view->burst && fabsf(distance - burst(view) * SWEEP) < 38;
}

void app_view_burst_glow(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y)
{
    if (view->burst) {
        const float b = burst(view);
        app_gfx_glow(gfx, x, y, 110 + 110 * b, 0xFFE2A0, .95f * (1 - b));
    }
}

/* A ring of sparks each way round, and embers drifting up. */
void app_view_burst_sparks(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y)
{
    enum { OUTER = 26, INNER = 14, EMBERS = 18 };
    if (!view->burst) {
        return;
    }
    const float b = burst(view), spread = ease(b);
    const uint32_t alpha = (uint32_t)(APP_GFX_OPAQUE * (1 - b * .8f));
    for (int i = 0; i < OUTER + INNER; ++i) {
        const bool inner = i >= OUTER;
        const float angle = inner ? TWO_PI * (float)(i - OUTER) / INNER - b * 1.4f : TWO_PI * (float)i / OUTER + b * 1.4f;
        const float radius = inner ? 26 + 90 * spread : 44 + 150 * spread;
        app_gfx_circle(gfx, x + app_math_sin(angle + TWO_PI / 4) * radius, y + app_math_sin(angle) * radius,
                       (inner ? 3.4f : 2.6f) * (1.15f - b), inner ? 0xFFF3C9 : FLAME, alpha);
    }
    for (int i = 0; i < EMBERS; ++i) {
        const float aside = (float)(i * 37 % 100) / 100 - .5f, lift = (float)(i * 61 % 100) / 100;
        app_gfx_circle(gfx, x + aside * (60 + 110 * b), y + 20 - (40 + 130 * lift) * b, 1.4f + 1.8f * lift,
                       i % 3 ? FLAME : WHITE, alpha);
    }
}

/* Clear of the panel's rounded corner, which has a radius of 60 pixels. */
enum { LIVES_LEFT = 30 };

void app_view_lives(const struct app_game_view *view, const app_gfx_t *gfx)
{
    for (int i = 0; i < APP_GAME_LIVES; ++i) {
        app_gfx_sprite(gfx, i < view->state.lives ? ART_HEART : ART_HEART_LOST, LIVES_LEFT + 10 + 23 * (float)i, 26, false,
                       APP_GFX_OPAQUE);
    }
    app_gfx_rounded(gfx, LIVES_LEFT, 46, 62, 12, 6, INK, 28);
    app_gfx_rounded(gfx, LIVES_LEFT + 3, 49, fmaxf(6, 56 * view->light), 6, 3, view->light < LOW_LIGHT ? ALARM : FLAME,
                    APP_GFX_OPAQUE);
}
