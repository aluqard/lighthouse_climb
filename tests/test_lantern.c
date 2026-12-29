// SPDX-License-Identifier: Apache-2.0
/* Mode menu and the rules of "keep the lantern": lives, stages, light, candles. */
#include <math.h>
#include "player.h"

static const float STUN_S = 1.0f;

static app_game_handle_t new_game(app_game_mode_t mode, uint32_t best)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 3, .tick_hz = HZ, .best = {1, 2, 3}, .lantern_best = best,
        .settings = {.difficulty = APP_GAME_GENTLE, .volume = 3, .brightness = 4, .mode = mode},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static app_game_handle_t playing(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN, 0);
    begin(game);
    (void)app_game_take_events(game);
    return game;
}

static void the_menu_starts_on_the_last_mode(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN, 70);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE && app_game_read(game).best == 70);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_MODES && app_game_read(game).row == APP_GAME_MODE_LANTERN);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING && state.lives == APP_GAME_LIVES && state.light == 1 && state.stage == 1);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_START);  /* nothing new to store */
    app_game_destroy(&game);
}

static void the_menu_walks_wraps_and_goes_back(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, 70);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int i = 0; i < 2 * (APP_GAME_MODE_COUNT + 1); ++i) {
        CHECK(app_game_read(game).phase == APP_GAME_MODES);
        CHECK(app_game_read(game).row == i % (APP_GAME_MODE_COUNT + 1));
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    for (int i = 0; i < APP_GAME_MODE_COUNT; ++i) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    CHECK(app_game_read(game).settings.mode == APP_GAME_MODE_CLASSIC && app_game_read(game).best == 1);
    app_game_destroy(&game);
}

static void choosing_another_mode_is_stored(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, 70);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    (void)app_game_take_events(game);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).settings.mode == APP_GAME_MODE_LANTERN && app_game_read(game).best == 70);
    CHECK(app_game_take_events(game) == (APP_GAME_EVENT_START | APP_GAME_EVENT_SETTING));
    app_game_destroy(&game);
}

static void a_damaged_mode_becomes_the_default(void)
{
    app_game_handle_t game = new_game((app_game_mode_t)77, 0);
    CHECK(app_game_read(game).settings.mode == APP_GAME_MODE_CLASSIC);
    app_game_destroy(&game);
}

static void a_miss_costs_a_life_and_keeps_the_place(void)
{
    app_game_handle_t game = playing();
    climb(game, 12);
    (void)app_game_take_events(game);
    const app_game_snapshot_t before = app_game_read(game);
    const app_game_button_t button = right_button(game);
    fall(game);
    app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING && state.lives == 2 && state.score == 12);
    CHECK(state.facing == before.facing && right_button(game) == button);
    CHECK(state.slip == (button == APP_GAME_BUTTON_CLIMB ? -before.facing : before.facing));
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_STUMBLED);

    /* Wick blinks; nothing moves and buttons do nothing. */
    run(game, STUN_S - .1f);
    app_game_press(game, button);
    state = app_game_read(game);
    CHECK(state.stun_ticks > 0 && state.score == 12 && state.lives == 2);
    CHECK(state.gap == before.gap && state.light == before.light);
    run(game, .15f);
    CHECK(app_game_read(game).stun_ticks == 0 && app_game_read(game).gap < before.gap);
    climb(game, 1);
    CHECK(app_game_read(game).score == 13);
    app_game_destroy(&game);
}

/* The water has not started yet, but the blinking must still end. */
static void a_miss_at_the_very_first_button_passes(void)
{
    app_game_handle_t game = playing();
    fall(game);
    CHECK(app_game_read(game).lives == 2 && app_game_read(game).stun_ticks > 0);
    run(game, STUN_S + .1f);
    CHECK(app_game_read(game).stun_ticks == 0);
    climb(game, 1);
    CHECK(app_game_read(game).score == 1);
    app_game_destroy(&game);
}

static void the_last_life_ends_the_game(void)
{
    app_game_handle_t game = playing();
    climb(game, 5);
    for (int lives = 2; lives >= 0; --lives) {
        CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
        (void)app_game_take_events(game);
        fall(game);
        CHECK(app_game_read(game).lives == lives);
        CHECK(!(app_game_take_events(game) & APP_GAME_EVENT_OVER) == (lives > 0));
        run(game, STUN_S);
    }
    CHECK(app_game_read(game).phase == APP_GAME_OVER && app_game_read(game).cause == APP_GAME_CAUSE_FELL);
    run(game, 1);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING && state.lives == 3 && state.score == 0 && state.light == 1);
    CHECK(state.settings.mode == APP_GAME_MODE_LANTERN && state.stun_ticks == 0);
    app_game_destroy(&game);
}

static void the_water_takes_a_life_and_falls_back(void)
{
    app_game_handle_t game = playing();
    climb(game, 1);
    while (app_game_read(game).lives == 3 && app_game_read(game).tick < 20 * HZ) {
        app_game_update(game);
    }
    app_game_snapshot_t state = app_game_read(game);
    CHECK(state.lives == 2 && state.gap >= 5 && state.stun_ticks > 0 && state.slip == 0);
    run(game, 20);
    state = app_game_read(game);
    CHECK(state.phase == APP_GAME_OVER && state.cause == APP_GAME_CAUSE_TIDE && state.score == 1);
    app_game_destroy(&game);
}

/* Climb without letting time pass, so only the wanted second is measured. */
static void five_stages_speed_up_every_50_steps(void)
{
    static const struct {
        uint32_t step, stage;
        float speed, burn_s;
    } STAGES[] = {
        {1, 1, 1.5f, 24}, {49, 1, 1.5f, 24}, {50, 2, 2.1f, 17}, {100, 3, 2.8f, 13}, {150, 4, 3.5f, 10.5f},
        {199, 4, 3.5f, 10.5f}, {200, 5, 4.2f, 9}, {260, 5, 4.2f, 9}, {900, 5, 4.2f, 9},
    };
    app_game_handle_t game = playing();
    for (size_t i = 0; i < sizeof(STAGES) / sizeof(STAGES[0]); ++i) {
        climb(game, STAGES[i].step - app_game_read(game).score);
        const app_game_snapshot_t before = app_game_read(game);
        CHECK(before.stage == STAGES[i].stage);
        run(game, .5f);
        const app_game_snapshot_t after = app_game_read(game);
        CHECK(fabsf((before.gap - after.gap) * 2 - STAGES[i].speed) < .02f);
        CHECK(fabsf((before.light - after.light) * 2 * STAGES[i].burn_s - 1) < .02f);
        CHECK(after.wave == APP_GAME_WAVE_CALM);
    }
    app_game_destroy(&game);
}

/* Keep ahead of the water without moving up to the next candle. */
static void a_dark_lantern_costs_a_life_and_half_lights_again(void)
{
    app_game_handle_t game = playing();
    climb(game, 1);
    while (app_game_read(game).light > .05f && app_game_read(game).phase == APP_GAME_PLAYING) {
        app_game_update(game);
        if (app_game_read(game).gap < 2) {
            climb(game, 1);
        }
    }
    CHECK(app_game_read(game).lives == 3 && app_game_read(game).score < app_game_read(game).candle);
    climb(game, 2);
    (void)app_game_take_events(game);
    run(game, 1.4f);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.lives == 2 && fabsf(state.light - .5f) < .02f);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_STUMBLED);
    app_game_destroy(&game);
}

static void candles_wait_about_every_40_steps(void)
{
    app_game_handle_t game = playing();
    uint32_t last = 0, shortest = 99, longest = 0;
    for (int i = 0; i < 60; ++i) {
        const uint32_t candle = app_game_read(game).candle;
        const uint32_t apart = candle - last;
        CHECK(candle > last && candle % APP_GAME_BEACON_STEPS != 0);
        shortest = apart < shortest ? apart : shortest;
        longest = apart > longest ? apart : longest;
        climb(game, candle - app_game_read(game).score - 1);
        run(game, .2f);
        CHECK(app_game_read(game).light < 1 && app_game_read(game).candle == candle);
        (void)app_game_take_events(game);
        climb(game, 1);
        CHECK(app_game_read(game).light == 1 && app_game_read(game).candle > candle);
        CHECK(app_game_take_events(game) & APP_GAME_EVENT_CANDLE);
        last = candle;
    }
    CHECK(shortest >= 35 && longest <= 45 && longest > shortest);
    app_game_destroy(&game);
}

static void every_100_steps_heal_one_life(void)
{
    app_game_handle_t game = playing();
    climb(game, 100);
    CHECK(app_game_read(game).lives == 3 && !(app_game_take_events(game) & APP_GAME_EVENT_LIFE_UP));
    fall(game);
    run(game, STUN_S);
    fall(game);
    run(game, STUN_S);
    climb(game, 99);
    CHECK(app_game_read(game).lives == 1);
    (void)app_game_take_events(game);
    climb(game, 1);
    CHECK(app_game_read(game).lives == 2 && (app_game_take_events(game) & APP_GAME_EVENT_LIFE_UP));
    climb(game, 100);
    CHECK(app_game_read(game).lives == 3);
    app_game_destroy(&game);
}

static void the_mode_has_its_own_best(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN, 10);
    begin(game);
    climb(game, 14);
    (void)app_game_take_events(game);
    for (int i = 0; i < 3; ++i) {
        fall(game);
        run(game, STUN_S);
    }
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_OVER && state.new_best && state.best == 14 && state.lantern_best == 14);
    CHECK(state.bests[0] == 1 && state.bests[1] == 2 && state.bests[2] == 3);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_NEW_BEST);
    app_game_destroy(&game);
}

static void a_pause_keeps_the_light(void)
{
    app_game_handle_t game = playing();
    climb(game, 5);
    run(game, .5f);
    const float light = app_game_read(game).light;
    app_game_toggle_pause(game);
    run(game, 5);
    app_game_toggle_pause(game);
    run(game, 2.9f);
    CHECK(app_game_read(game).light == light);
    app_game_set_module(game, false);
    run(game, 5);
    CHECK(app_game_read(game).light == light);
    app_game_destroy(&game);
}

/* The basic game stays as it was, and only it gives hints. */
static void the_basic_mode_has_no_lives_or_candles(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, 0);
    app_game_button_t hint;
    begin(game);
    climb(game, 3);
    CHECK(app_game_read(game).lives == 0 && app_game_read(game).candle == 0 && app_game_hint(game, &hint));
    fall(game);
    CHECK(app_game_read(game).phase == APP_GAME_OVER);
    app_game_destroy(&game);
    game = playing();
    climb(game, 3);
    CHECK(!app_game_hint(game, &hint));
    app_game_destroy(&game);
}

int main(void)
{
    the_menu_starts_on_the_last_mode();
    the_menu_walks_wraps_and_goes_back();
    choosing_another_mode_is_stored();
    a_damaged_mode_becomes_the_default();
    a_miss_costs_a_life_and_keeps_the_place();
    a_miss_at_the_very_first_button_passes();
    the_last_life_ends_the_game();
    the_water_takes_a_life_and_falls_back();
    five_stages_speed_up_every_50_steps();
    a_dark_lantern_costs_a_life_and_half_lights_again();
    candles_wait_about_every_40_steps();
    every_100_steps_heal_one_life();
    the_mode_has_its_own_best();
    a_pause_keeps_the_light();
    the_basic_mode_has_no_lives_or_candles();
    return check_report("lantern mode");
}
