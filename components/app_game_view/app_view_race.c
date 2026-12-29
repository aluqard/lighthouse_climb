// SPDX-License-Identifier: Apache-2.0
#include <stdio.h>
#include "private/app_view.h"

enum {
    SIGN_X = FLOOR_X,
    BAR_X = 460,
    BAR_TOP = 236,
    BAR_HEIGHT = 170,
    RESULT_SEA_Y = 330,
    GHOST_ALPHA = 17,
};

static unsigned long tenths(uint32_t ticks)
{
    return (unsigned long)((uint64_t)ticks * 10 / APP_GAME_VIEW_TICK_HZ);
}

void app_view_time(char *text, size_t size, uint32_t ticks)
{
    const unsigned long time = tenths(ticks);
    snprintf(text, size, "%lu:%02lu.%lu", time / 600, time / 10 % 60, time % 10);
}

bool app_view_record(const app_gfx_t *gfx, char *text, size_t size, const app_game_snapshot_t *state, uint8_t target)
{
    const app_game_run_t *run = &state->records[target];
    char time[TEXT_CAPACITY / 2];
    app_view_time(time, sizeof(time), run->ticks);
    snprintf(text, size, app_view_words(gfx, TEXT_RECORD), (unsigned long)run->steps, time);
    return run->steps > 0;
}

static float bar_y(const struct app_game_view *view, uint32_t step)
{
    return BAR_TOP + BAR_HEIGHT - BAR_HEIGHT * (float)step / (float)view->state.goal;
}

void app_view_race_sign(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    const bool ghost = state->rival.steps > 0;
    const long lead = (long)state->score - (long)state->ghost_step;
    char text[TEXT_CAPACITY];
    snprintf(text, sizeof(text), ghost && lead ? "%+ld" : "%ld", ghost ? lead : (long)(state->goal - state->score));
    app_gfx_rounded(gfx, SIGN_X - 31, 146, 62, 74, 18, INK, 26);
    app_gfx_text(gfx, ART_FONT_HEAD, text, SIGN_X, 172, APP_GFX_CENTER, !ghost ? WHITE : lead < 0 ? ROSE : MINT,
                 APP_GFX_OPAQUE);
    app_view_text(gfx, ghost ? TEXT_LEAD : TEXT_LEFT_TO_GO, SIGN_X, 201, PALE, APP_GFX_OPAQUE);

    const float my_y = bar_y(view, state->score);
    app_gfx_rounded(gfx, BAR_X - 5, BAR_TOP - 5, 10, BAR_HEIGHT + 10, 5, INK, 28);
    for (int i = 1; i < 4; ++i) {
        app_gfx_rounded(gfx, BAR_X - 3, BAR_TOP + BAR_HEIGHT * (float)i / 4, 6, 2, 1, UNLIT, APP_GFX_OPAQUE);
    }
    app_gfx_rounded(gfx, BAR_X - 2, my_y, 4, BAR_TOP + BAR_HEIGHT - my_y, 2, FLAME, APP_GFX_OPAQUE);
    if (ghost) {
        const float y = bar_y(view, state->ghost_step);
        app_gfx_circle(gfx, BAR_X, y, 9, INK, APP_GFX_OPAQUE);
        app_gfx_circle(gfx, BAR_X, y, 7, PALE, APP_GFX_OPAQUE);
        app_gfx_circle(gfx, BAR_X - 2.4f, y - 1, 1.5f, INK, APP_GFX_OPAQUE);
        app_gfx_circle(gfx, BAR_X + 2.4f, y - 1, 1.5f, INK, APP_GFX_OPAQUE);
    }
    app_gfx_circle(gfx, BAR_X, my_y, 7, FLAME, APP_GFX_OPAQUE);
}

/* The best run climbs along while it is within the visible stairs. */
void app_view_ghost(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    const uint32_t step = state->ghost_step, last = view->first_step + view->steps;
    if (!state->rival.steps || step < view->first_step || step >= last) {
        return;
    }
    const uint32_t from = step > view->first_step ? step - 1 : step;
    const float t = unit((float)state->ghost_ticks / HOP_TICKS);
    const float before = column_of(view, from), column = column_of(view, step);
    const float height = (float)from + (float)(step - from) * t + .45f * 4 * t * (1 - t);
    const float y = screen_y(view, height) - 4;
    app_gfx_sprite(gfx, ART_WICK_DARK, screen_x(view, before + (column - before) * t), y, column < before,
                   app_view_below_score(y - 20) * GHOST_ALPHA / APP_GFX_OPAQUE);
}

void app_view_race_hud(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    char text[TEXT_CAPACITY];
    app_view_time(text, sizeof(text), state->race_ticks);
    app_gfx_text(gfx, ART_FONT_SCORE, text, WIDTH / 2, 50, APP_GFX_CENTER, WHITE, APP_GFX_OPAQUE);
    if (state->stun_ticks) {
        app_view_notice(gfx, TEXT_STUMBLED, 160, ALARM, WHITE, APP_GFX_OPAQUE);
        return;
    }
    snprintf(text, sizeof(text), app_view_words(gfx, TEXT_PROGRESS), (unsigned long)state->score, (unsigned long)state->goal);
    app_gfx_text(gfx, ART_FONT_LABEL, text, WIDTH / 2, 92, APP_GFX_CENTER, FLAME, APP_GFX_OPAQUE);
}

/* How the run compares with the ghost; returns the color. */
static uint32_t compare(const app_gfx_t *gfx, const app_game_snapshot_t *state, char *text, size_t size)
{
    char time[TEXT_CAPACITY / 2];
    if (state->cause != APP_GAME_CAUSE_ARRIVED) {
        if (state->rival.steps) {
            app_view_time(time, sizeof(time), state->rival.ticks);
            snprintf(text, size, app_view_words(gfx, TEXT_BEST_RECORD), (unsigned long)state->rival.steps, time);
        } else {
            snprintf(text, size, "%s", app_view_words(gfx, TEXT_NO_RECORD));
        }
        return PALE;
    }
    if (state->rival.steps < state->goal) {
        snprintf(text, size, "%s", app_view_words(gfx, TEXT_FIRST_ARRIVAL));
        return MINT;
    }
    if (state->race_ticks == state->rival.ticks) {
        snprintf(text, size, "%s", app_view_words(gfx, TEXT_TIED));
        return PALE;
    }
    const bool faster = state->race_ticks < state->rival.ticks;
    const unsigned long apart = tenths(faster ? state->rival.ticks - state->race_ticks
                                       : state->race_ticks - state->rival.ticks);
    snprintf(text, size, app_view_words(gfx, faster ? TEXT_FASTER : TEXT_SLOWER), apart / 10, apart % 10);
    return faster ? MINT : ROSE;
}

void app_view_result(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    const bool arrived = state->cause == APP_GAME_CAUSE_ARRIVED;
    char time[TEXT_CAPACITY / 2], text[TEXT_CAPACITY];
    app_view_time(time, sizeof(time), state->race_ticks);
    app_view_lantern_light(view, gfx, 228, 262, 150, .72f);
    app_gfx_sprite(gfx, ART_WICK_TITLE, WIDTH / 2 - 4, RESULT_SEA_Y, false, APP_GFX_OPAQUE);
    app_view_sea(view, gfx, RESULT_SEA_Y, 1);
    app_view_text(gfx, state->new_best ? TEXT_NEW_BEST : arrived ? TEXT_ARRIVED : TEXT_SO_FAR, WIDTH / 2, 44,
                  state->new_best ? FLAME : PALE, APP_GFX_OPAQUE);

    /* The goal is what counts: a time when it was reached, a height otherwise. */
    snprintf(text, sizeof(text), app_view_words(gfx, arrived ? TEXT_STEPS_LABEL : TEXT_STEPS_SCORE),
             (unsigned long)state->score);
    app_gfx_text(gfx, ART_FONT_SCORE, arrived ? time : text, WIDTH / 2, 94, APP_GFX_CENTER, WHITE, APP_GFX_OPAQUE);
    app_gfx_text(gfx, ART_FONT_LABEL, arrived ? text : time, WIDTH / 2, 138, APP_GFX_CENTER, FLAME, APP_GFX_OPAQUE);
    const uint32_t color = compare(gfx, state, text, sizeof(text));
    const float width = (float)app_gfx_text_width(gfx, ART_FONT_LABEL, text) + 36;
    app_gfx_rounded(gfx, WIDTH / 2 - width / 2, 367, width, 34, 17, INK, 28);
    app_gfx_text(gfx, ART_FONT_LABEL, text, WIDTH / 2, 384, APP_GFX_CENTER, color, APP_GFX_OPAQUE);
    app_view_key_hint(gfx, true, 440, TEXT_HOME);
    app_view_key_hint(gfx, false, 440, TEXT_AGAIN);
}
