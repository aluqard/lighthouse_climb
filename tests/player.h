// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "app_game.h"
#include "check.h"

/* A player for the rule tests: finds the right button and presses it. */
enum { HZ = 60 };

static inline void run(app_game_handle_t game, float seconds)
{
    for (int i = 0; i < (int)(seconds * HZ + .5f); ++i) {
        app_game_update(game);
    }
}

/* From the title through the menus into a game of the stored mode. */
static inline void begin(app_game_handle_t game)
{
    for (int i = 0; i < 4 && app_game_read(game).phase != APP_GAME_PLAYING; ++i) {
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
    }
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
}

/* The button that keeps Wick on the stairs. */
static inline app_game_button_t right_button(app_game_handle_t game)
{
    const app_game_snapshot_t state = app_game_read(game);
    int32_t here = 0, next = 0;
    CHECK(app_game_step_column(game, state.score, &here));
    CHECK(app_game_step_column(game, state.score + 1, &next));
    CHECK(next - here == 1 || next - here == -1);
    return next - here == state.facing ? APP_GAME_BUTTON_CLIMB : APP_GAME_BUTTON_TURN;
}

static inline void climb(app_game_handle_t game, uint32_t steps)
{
    for (uint32_t i = 0; i < steps; ++i) {
        app_game_press(game, right_button(game));
    }
}

static inline void fall(app_game_handle_t game)
{
    app_game_press(game, right_button(game) == APP_GAME_BUTTON_CLIMB ? APP_GAME_BUTTON_TURN
                   : APP_GAME_BUTTON_CLIMB);
}
