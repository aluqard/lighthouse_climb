// SPDX-License-Identifier: Apache-2.0
#include <stdio.h>
#include "private/app_view.h"

void app_view_title(struct app_game_view *view, const app_gfx_t *gfx)
{
    static const int16_t STEPS[][2] = {
        {406, 304}, {74, 304}, {356, 338}, {124, 338}, {306, 372}, {174, 372}, {240, 340}
    };
    const app_game_snapshot_t *state = &view->state;
    app_view_lantern_light(view, gfx, 228, 268, 190, .72f);
    for (size_t i = 0; i < sizeof(STEPS) / sizeof(STEPS[0]); ++i) {
        app_gfx_sprite(gfx, ART_STEP_0, STEPS[i][0], STEPS[i][1], false, APP_GFX_OPAQUE);
    }
    app_gfx_sprite(gfx, ART_WICK_TITLE, 236, 336, false, APP_GFX_OPAQUE);
    app_view_sea(view, gfx, TITLE_SEA_Y, 1);
    app_view_text(gfx, TEXT_TITLE, WIDTH / 2, 78, WHITE, APP_GFX_OPAQUE);
    app_view_text(gfx, state->module_present ? TEXT_TAGLINE : TEXT_TOUCH_PLAY, WIDTH / 2, 126, PALE, APP_GFX_OPAQUE);
    if (state->best) {
        char text[TEXT_CAPACITY];
        snprintf(text, sizeof(text), app_view_words(gfx, TEXT_BEST), (unsigned long)state->best);
        if (state->settings.mode == APP_GAME_MODE_CHALLENGE) {
            (void)app_view_record(gfx, text, sizeof(text), state, state->settings.target);
        }
        app_gfx_text(gfx, ART_FONT_LABEL, text, WIDTH / 2, 160, APP_GFX_CENTER, FLAME, APP_GFX_OPAQUE);
    }
    app_view_text_left(gfx, state->settings.mode == APP_GAME_MODE_LANTERN ? TEXT_LANTERN_LABEL
                       : state->settings.mode == APP_GAME_MODE_CHALLENGE ? TEXT_CHALLENGE_LABEL
                       : TEXT_GENTLE + (int)state->settings.difficulty, 32, 28, PALE);
    app_view_battery(view, gfx, 456, 28);
    app_view_key(gfx, true, 440, ART_KEY_SETTINGS, TEXT_SETTINGS);
    app_view_key_hint(gfx, false, 440, TEXT_START);
}

/* The last row of a menu, and the buttons. */
static void draw_back(const app_gfx_t *gfx, float top, bool selected, int go)
{
    app_view_row(gfx, top, MENU_BACK_HEIGHT, selected);
    app_view_text_left(gfx, TEXT_BACK, 48, top + MENU_BACK_HEIGHT / 2, selected ? WHITE : PALE);
    app_view_key(gfx, true, 440, ART_KEY_NEXT, TEXT_NEXT);
    app_view_key(gfx, false, 440, selected ? ART_KEY_TURN : ART_KEY_CLIMB, selected ? TEXT_BACK : go);
}

void app_view_modes(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    const uint32_t bests[APP_GAME_MODE_COUNT] = {
        state->bests[state->settings.difficulty], state->lantern_best, state->records[state->settings.target].steps
    };
    app_view_sea(view, gfx, SETTINGS_SEA_Y, 1);
    app_view_text_left(gfx, TEXT_MODES_HEAD, 28, 44, WHITE);
    for (int mode = 0; mode < APP_GAME_MODE_COUNT; ++mode) {
        const float top = MODE_TOP + MODE_PITCH * (float)mode;
        app_view_row(gfx, top, MODE_HEIGHT, mode == state->row);
        app_view_text_left(gfx, TEXT_MODE_CLASSIC + mode, 48, top + 28, mode == state->row ? WHITE : PALE);
        app_view_text_left(gfx, TEXT_ABOUT_CLASSIC + mode, 48, top + 58, PALE);
        if (bests[mode]) {
            char text[TEXT_CAPACITY];
            snprintf(text, sizeof(text), app_view_words(gfx, TEXT_BEST), (unsigned long)bests[mode]);
            if (mode == APP_GAME_MODE_CHALLENGE) {
                (void)app_view_record(gfx, text, sizeof(text), state, state->settings.target);
            }
            app_gfx_text(gfx, ART_FONT_LABEL, text, 436, top + 41, APP_GFX_RIGHT, FLAME, APP_GFX_OPAQUE);
        }
    }
    draw_back(gfx, MODE_TOP + MODE_PITCH * APP_GAME_MODE_COUNT, state->row == APP_GAME_MODE_COUNT, TEXT_START);
}

void app_view_targets(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    app_view_sea(view, gfx, SETTINGS_SEA_Y, 1);
    app_view_text_left(gfx, TEXT_TARGETS_HEAD, 28, 44, WHITE);
    for (uint8_t target = 0; target < APP_GAME_TARGET_COUNT; ++target) {
        const float top = TARGET_TOP + TARGET_PITCH * (float)target, middle = top + TARGET_HEIGHT / 2;
        const bool selected = target == state->row;
        const app_game_run_t *run = &state->records[target];
        const uint32_t goal = (target + 1U) * APP_GAME_TARGET_STEPS;
        char text[TEXT_CAPACITY];
        app_view_row(gfx, top, TARGET_HEIGHT, selected);
        snprintf(text, sizeof(text), app_view_words(gfx, TEXT_STEPS), (unsigned long)goal);
        app_gfx_text(gfx, ART_FONT_ITEM, text, 48, middle, APP_GFX_LEFT, selected ? WHITE : PALE, APP_GFX_OPAQUE);
        const bool known = app_view_record(gfx, text, sizeof(text), state, target);
        if (run->steps == goal) {
            app_view_time(text, sizeof(text), run->ticks);
        }
        app_gfx_text(gfx, ART_FONT_LABEL, known ? text : app_view_words(gfx, TEXT_NO_RECORD), 436, middle,
                     APP_GFX_RIGHT, known ? FLAME : UNLIT, APP_GFX_OPAQUE);
    }
    draw_back(gfx, TARGET_TOP + TARGET_PITCH * APP_GAME_TARGET_COUNT, state->row == APP_GAME_TARGET_COUNT, TEXT_GO);
}

static void draw_level(const app_gfx_t *gfx, float middle, uint32_t level, bool rising)
{
    for (uint32_t i = 0; i < APP_GAME_LEVELS; ++i) {
        const float height = rising ? 14 + 5 * (float)i : 34;
        app_gfx_rounded(gfx, 190 + 34 * (float)i, middle + 17 - height, 26, height, 6, i < level ? FLAME : UNLIT,
                        APP_GFX_OPAQUE);
    }
    char text[8];
    snprintf(text, sizeof(text), "%u%%", (unsigned)(level * 100 / APP_GAME_LEVELS) % 1000);
    app_gfx_text(gfx, ART_FONT_LABEL, level ? text : app_view_words(gfx, TEXT_OFF), 438, middle, APP_GFX_RIGHT, WHITE,
                 APP_GFX_OPAQUE);
}

void app_view_settings(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    const app_game_settings_t *settings = &state->settings;
    app_view_sea(view, gfx, SETTINGS_SEA_Y, 1);
    app_view_text_left(gfx, TEXT_SETTINGS_HEAD, 28, 48, WHITE);
    app_view_battery(view, gfx, 452, 48);
    if (view->battery.known && view->battery.charging) {
        app_gfx_text(gfx, ART_FONT_BODY, app_view_words(gfx, TEXT_CHARGING), 452, 74, APP_GFX_RIGHT, MINT, APP_GFX_OPAQUE);
    }
    for (uint8_t row = 0; row < APP_GAME_SETTINGS_ROWS; ++row) {
        const app_game_item_t item = app_game_settings_item(state, row);
        const float top = ITEM_TOP + ITEM_PITCH * (float)row, middle = top + ITEM_HEIGHT / 2;
        const bool selected = item == state->item;
        const bool resumes = item == APP_GAME_ITEM_BACK && state->settings_open;
        app_view_row(gfx, top, ITEM_HEIGHT, selected);
        app_view_text_left(gfx, resumes ? TEXT_ITEM_RESUME : TEXT_ITEM_DIFFICULTY + (int)item, 48, middle,
                           selected ? WHITE : PALE);
        if (item == APP_GAME_ITEM_DIFFICULTY) {
            for (int i = 0; i < APP_GAME_DIFFICULTY_COUNT; ++i) {
                const bool chosen = i == (int)settings->difficulty;
                const float left = 190 + 86 * (float)i;
                app_gfx_rounded(gfx, left, middle - 19, 78, 38, 19, chosen ? FLAME : UNLIT, APP_GFX_OPAQUE);
                app_view_text(gfx, TEXT_GENTLE + i, left + 39, middle, chosen ? INK : PALE, APP_GFX_OPAQUE);
            }
        } else if (item == APP_GAME_ITEM_VOLUME) {
            draw_level(gfx, middle, settings->volume, true);
        } else if (item == APP_GAME_ITEM_BRIGHTNESS) {
            draw_level(gfx, middle, settings->brightness, false);
        } else if (item == APP_GAME_ITEM_LANGUAGE) {
            app_gfx_rounded(gfx, 190, middle - 19, 250, 38, 19, FLAME, APP_GFX_OPAQUE);
            app_view_text(gfx, TEXT_LANGUAGE, 315, middle, INK, APP_GFX_OPAQUE);
        } else if (item == APP_GAME_ITEM_LEAVE) {
            app_gfx_text(gfx, ART_FONT_BODY, app_view_words(gfx, TEXT_RECORD_KEPT), 438, middle, APP_GFX_RIGHT, PALE,
                         APP_GFX_OPAQUE);
        }
    }
    app_view_key(gfx, true, 440, ART_KEY_NEXT, TEXT_NEXT);
    if (state->item == APP_GAME_ITEM_LEAVE) {
        app_view_key(gfx, false, 440, ART_KEY_TURN, TEXT_QUIT);
    } else if (state->item != APP_GAME_ITEM_BACK) {
        app_view_key(gfx, false, 440, ART_KEY_CHANGE, TEXT_CHANGE);
    } else if (state->settings_open) {
        app_view_key(gfx, false, 440, ART_KEY_CLIMB, TEXT_RESUME);
    } else {
        app_view_key(gfx, false, 440, ART_KEY_TURN, TEXT_BACK);
    }
}

void app_view_over(struct app_game_view *view, const app_gfx_t *gfx)
{
    const app_game_snapshot_t *state = &view->state;
    if (state->phase_ticks < OVER_SCENE_TICKS) {
        app_view_world(view, gfx);
        if (challenge_mode(view)) {
            app_view_race_hud(view, gfx);
        } else {
            app_view_hud(view, gfx);
        }
        return;
    }
    if (challenge_mode(view)) {
        app_view_result(view, gfx);
        return;
    }
    const float t = ease((float)(state->phase_ticks - OVER_SCENE_TICKS) / OVER_RISE_TICKS);
    const float from = sea_level(view);
    const float sea = from + (OVER_SEA_Y - from) * t;
    app_gfx_sprite(gfx, ART_WICK_OVER, WIDTH / 2, sea + 16 + app_math_sin(seconds(view) * 1.7f) * 3, false, APP_GFX_OPAQUE);
    app_view_sea(view, gfx, sea, 1);

    const uint32_t alpha = (uint32_t)(t * APP_GFX_OPAQUE);
    char text[TEXT_CAPACITY];
    app_view_text(gfx, state->new_best ? TEXT_NEW_BEST : TEXT_LIGHT_OUT, WIDTH / 2, 58,
              state->new_best ? FLAME : PALE, alpha);
    snprintf(text, sizeof(text), "%lu", (unsigned long)state->score);
    app_gfx_text(gfx, ART_FONT_GIANT, text, WIDTH / 2, 130, APP_GFX_CENTER, WHITE, alpha);
    if (state->score < state->best) {
        snprintf(text, sizeof(text), app_view_words(gfx, TEXT_BEST_AND_LEFT), (unsigned long)state->best,
                 (unsigned long)(state->best - state->score));
    } else {
        snprintf(text, sizeof(text), app_view_words(gfx, TEXT_BEST), (unsigned long)state->best);
    }
    app_gfx_text(gfx, ART_FONT_LABEL, text, WIDTH / 2, 198, APP_GFX_CENTER, FLAME, alpha);
    app_view_text(gfx, state->cause == APP_GAME_CAUSE_FELL ? TEXT_FELL
                  : state->cause == APP_GAME_CAUSE_DARK ? TEXT_BURNT_OUT : TEXT_CAUGHT, WIDTH / 2, 368, WHITE, alpha);
    app_view_key_hint(gfx, true, 432, TEXT_HOME);
    app_view_key_hint(gfx, false, 432, TEXT_AGAIN);
}
