// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include <stdio.h>
#include "private/app_view.h"

static place_t wick_place(const struct app_game_view *view)
{
    const app_game_snapshot_t *state = &view->state;
    const bool fell = state->phase == APP_GAME_OVER && state->cause == APP_GAME_CAUSE_FELL;
    const float ticks = (float)(fell ? state->phase_ticks : state->step_ticks);
    const float t = unit(ticks / HOP_TICKS);
    place_t place = {
        view->hop_from.x + (view->hop_to.x - view->hop_from.x) * t,
        view->hop_from.y + (view->hop_to.y - view->hop_from.y) * t + .45f * 4 * t * (1 - t),
    };
    if (fell && ticks > HOP_TICKS) {
        const float drop = (ticks - HOP_TICKS) / APP_GAME_VIEW_TICK_HZ;
        place.y -= 34 * drop * drop;
    }
    return place;
}

static void draw_sparks(const struct app_game_view *view, const app_gfx_t *gfx)
{
    for (int i = 0; i < SPARK_COUNT; ++i) {
        const spark_t *spark = &view->sparks[i];
        if (spark->left) {
            app_gfx_circle(gfx, spark->x, spark->y, 2.6f, spark->color,
                           APP_GFX_OPAQUE * spark->left / SPARK_TICKS + 4U);
        }
    }
}

uint32_t app_view_below_score(float top)
{
    return (uint32_t)(unit((top - HUD_BOTTOM) / 26) * APP_GFX_OPAQUE);
}

/* (light_x, light_y) is Wick's lantern. */
static void draw_steps(const struct app_game_view *view, const app_gfx_t *gfx, float light_x, float light_y)
{
    const app_game_snapshot_t *state = &view->state;
    for (uint32_t i = view->steps; i-- > 0;) {
        const uint32_t step = view->first_step + i;
        if (state->goal && step > state->goal) {
            continue;  /* the stairs end at the goal of a challenge */
        }
        const float x = screen_x(view, (float)view->columns[i]), y = screen_y(view, (float)step);
        const float dx = x - light_x, dy = y - light_y, distance = sqrtf(dx * dx + dy * dy);
        const uint32_t alpha = (uint32_t)((float)app_view_below_score(y) * app_view_seen(view, distance));
        const bool beacon = step > 0 && step % APP_GAME_BEACON_STEPS == 0;
        const bool lit = beacon && state->score >= step;
        const art_sprite_id_t first = lit || app_view_flashes(view, distance) ? ART_STEP_LIT_0 : ART_STEP_0;
        app_gfx_sprite(gfx, (art_sprite_id_t)(first + step / PALETTE_STEPS % PALETTE_COUNT), x, y, false, alpha);
        if (beacon) {
            if (lit) {
                app_gfx_glow(gfx, x, y - 52, 78, FLAME, .7f);
            }
            app_gfx_sprite(gfx, lit ? ART_BUOY_LIT : ART_BUOY, x, y - 4, false, app_view_below_score(y - 64));
        }
        if (state->candle && step == state->candle) {
            const uint32_t shown = app_view_below_score(y - 36);
            app_gfx_glow(gfx, x, y - 32, 46, FLAME, .75f * (float)shown / APP_GFX_OPAQUE);
            app_gfx_sprite(gfx, ART_CANDLE, x, y - 4, false, shown);
        }
    }
}

/* Floor or stage number, and a bar for the way to the next one. */
static void draw_floor(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const uint32_t score = view->state.score, climbed = score % APP_GAME_BEACON_STEPS;
    const bool stages = lantern_mode(view);
    const uint32_t floor = score / APP_GAME_BEACON_STEPS + 1, number = stages ? view->state.stage : floor;
    const bool fresh = floor > 1 && number == floor && climbed < FLOOR_FRESH_STEPS;
    char text[12];
    snprintf(text, sizeof(text), "%lu", (unsigned long)number);
    app_gfx_rounded(gfx, FLOOR_X - 31, 146, 62, 74, 18, fresh ? FLAME : INK, fresh ? APP_GFX_OPAQUE : 26);
    app_gfx_text(gfx, ART_FONT_HEAD, text, FLOOR_X, 172, APP_GFX_CENTER, fresh ? INK : WHITE, APP_GFX_OPAQUE);
    app_view_text(gfx, stages ? TEXT_STAGE : TEXT_FLOOR, FLOOR_X, 201, fresh ? INK : PALE, APP_GFX_OPAQUE);
    const float filled = FLOOR_BAR_HEIGHT * (float)climbed / APP_GAME_BEACON_STEPS;
    app_gfx_rounded(gfx, FLOOR_BAR_X - 5, FLOOR_BAR_BOTTOM - FLOOR_BAR_HEIGHT - 3, 10, FLOOR_BAR_HEIGHT + 6, 5, INK, 26);
    app_gfx_rounded(gfx, FLOOR_BAR_X - 2, FLOOR_BAR_BOTTOM - filled, 4, filled, 2, FLAME, APP_GFX_OPAQUE);
    app_gfx_circle(gfx, FLOOR_BAR_X, FLOOR_BAR_BOTTOM - filled, 6, FLAME, APP_GFX_OPAQUE);
}

/* Wick right after losing a life: a blink, a lunge into the gap, three stars. */
static void draw_stunned(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y, bool mirrored)
{
    const uint32_t left = view->state.stun_ticks;
    const bool visible = left / 6 % 2;
    app_gfx_sprite(gfx, visible ? ART_WICK : ART_WICK_DARK, x, y, mirrored, visible ? APP_GFX_OPAQUE : 8);
    for (int i = 0; i < 3; ++i) {
        const float angle = 2.0944f * (float)i + (float)left * .12f;
        app_gfx_circle(gfx, x + app_math_sin(angle + 1.5708f) * 26, y - 78 + app_math_sin(angle) * 7, 4, FLAME,
                       APP_GFX_OPAQUE);
    }
}

/* Way out and back into the gap Wick stepped at, 0..1..0. */
static float stumble(const struct app_game_view *view)
{
    return view->stun_age < STUMBLE_TICKS ? app_math_sin(3.1416f * (float)view->stun_age / STUMBLE_TICKS) : 0;
}

void app_view_world(struct app_game_view *view, const app_gfx_t *gfx)
{
    if (!challenge_mode(view)) {
        draw_floor(view, gfx);  /* wide stairs pass in front of it */
    }
    const place_t place = wick_place(view);
    const bool stunned = view->state.stun_ticks > 0;
    const float lunge = stunned ? stumble(view) : 0;
    const float x = screen_x(view, place.x) + 24 * lunge * (float)view->state.slip;
    const float y = screen_y(view, place.y) - 4 + 8 * lunge;
    const bool lit = lantern_lit(view);
    const bool mirrored = view->state.facing < 0;
    const float light_x = x + (mirrored ? 5 : -5), light_y = y - 31;
    draw_steps(view, gfx, light_x, light_y);
    if (challenge_mode(view)) {
        app_view_race_sign(view, gfx);  /* never hidden, it replaces a ghost out of sight */
        app_view_ghost(view, gfx);
    }
    app_view_burst_glow(view, gfx, light_x, light_y);
    if (lit && lantern_mode(view)) {
        app_view_lantern_light(view, gfx, light_x, light_y, 46 + 78 * view->light, .35f + .4f * view->light);
    } else if (lit) {
        app_view_lantern_light(view, gfx, light_x, light_y, 108, .72f);
    }
    if (stunned) {
        draw_stunned(view, gfx, x, y, mirrored);
    } else {
        app_gfx_sprite(gfx, lit ? ART_WICK : ART_WICK_DARK, x, y, mirrored, APP_GFX_OPAQUE);
    }
    app_view_burst_sparks(view, gfx, light_x, light_y);
    draw_sparks(view, gfx);
    app_view_sea(view, gfx, sea_level(view), view->swell);
}

void app_view_hud(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    char text[32];
    snprintf(text, sizeof(text), "%lu", (unsigned long)state->score);
    app_gfx_text(gfx, ART_FONT_SCORE, text, WIDTH / 2, 50, APP_GFX_CENTER, WHITE, APP_GFX_OPAQUE);
    const bool rough = state->wave == APP_GAME_WAVE_WARNING || state->wave == APP_GAME_WAVE_SURGE;
    if (rough && state->phase == APP_GAME_PLAYING) {
        const bool bright = state->wave == APP_GAME_WAVE_SURGE || (state->tick / 9) % 2;
        app_view_notice(gfx, TEXT_BIG_WAVE, 144, ALARM, WHITE, bright ? APP_GFX_OPAQUE : APP_GFX_OPAQUE / 2);
        return;
    }
    if (lantern_mode(view)) {
        app_view_lives(view, gfx);
        if (state->stun_ticks) {
            app_view_notice(gfx, TEXT_LIFE_LOST, 220, ALARM, WHITE, APP_GFX_OPAQUE);
            return;
        }
        if (view->notice) {
            app_view_notice(gfx, TEXT_LIFE_UP, 240, MINT, INK, APP_GFX_OPAQUE);
            return;
        }
    }
    const uint32_t best = state->score > state->best ? state->score : state->best;
    snprintf(text, sizeof(text), app_view_words(gfx, TEXT_BEST_SMALL), (unsigned long)best);
    app_gfx_text(gfx, ART_FONT_BODY, text, WIDTH / 2, 90, APP_GFX_CENTER,
                 state->score > state->best ? FLAME : PALE, APP_GFX_OPAQUE);
}

void app_view_playing(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    app_view_world(view, gfx);
    if (challenge_mode(view)) {
        app_view_race_hud(view, gfx);
    } else {
        app_view_hud(view, gfx);
    }
    if (!state->module_present && !state->paused) {
        app_view_touch_pads(view, gfx, state->tide_running && !view->hint);
    }
    if (!state->tide_running && !state->paused) {
        app_view_key_hint(gfx, true, 440, TEXT_TURN);
        app_view_key_hint(gfx, false, 440, TEXT_CLIMB);
        if (!state->module_present) {
            app_gfx_rounded(gfx, 74, 370, 332, 34, 17, INK, 28);
            app_view_text(gfx, TEXT_TOUCH_HOW, WIDTH / 2, 387, WHITE, APP_GFX_OPAQUE);
        }
    } else if (view->hint) {
        app_view_key_hint(gfx, view->hint < 0, 440, view->hint < 0 ? TEXT_TURN : TEXT_CLIMB);
    }
    if (state->paused) {
        app_gfx_rounded(gfx, 70, 166, 340, 118, 30, INK, 27);
        app_view_text(gfx, state->unplugged ? TEXT_UNPLUGGED : TEXT_PAUSED,
                      WIDTH / 2, 205, WHITE, APP_GFX_OPAQUE);
        app_view_text(gfx, state->unplugged ? TEXT_UNPLUGGED_HINT : TEXT_PAUSED_HINT, WIDTH / 2, 249, FLAME, APP_GFX_OPAQUE);
        if (challenge_mode(view)) {
            app_view_key_hint(gfx, true, 440, TEXT_GIVE_UP);
        }
    } else if (state->countdown_ticks) {
        char text[12];
        snprintf(text, sizeof(text), "%lu", (unsigned long)(state->countdown_ticks + APP_GAME_VIEW_TICK_HZ - 1) /
                 APP_GAME_VIEW_TICK_HZ);
        app_gfx_circle(gfx, WIDTH / 2, 222, 72, INK, 25);
        app_gfx_text(gfx, ART_FONT_GIANT, text, WIDTH / 2, 222, APP_GFX_CENTER, WHITE, APP_GFX_OPAQUE);
    }
}
