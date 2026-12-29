// SPDX-License-Identifier: Apache-2.0
/* Rules of the challenge mode: goals, the clock, records and the ghost. */
#include <string.h>
#include "player.h"

enum { STUN_TICKS = 2 * HZ };

static app_game_handle_t new_game(uint32_t seed, uint8_t target)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = seed, .tick_hz = HZ, .best = {1, 2, 3}, .lantern_best = 4,
        .settings = {.volume = 3, .brightness = 4, .mode = APP_GAME_MODE_CHALLENGE, .target = target},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static app_game_handle_t playing(uint8_t target)
{
    app_game_handle_t game = new_game(3, target);
    begin(game);
    (void)app_game_take_events(game);
    return game;
}

static void again(app_game_handle_t game)
{
    run(game, 1);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
    (void)app_game_take_events(game);
}

/* Climb to a height with one press every `interval` ticks; no press in the last tick. */
static void race_to(app_game_handle_t game, uint32_t steps, int interval)
{
    while (app_game_read(game).phase == APP_GAME_PLAYING && app_game_read(game).score < steps) {
        app_game_press(game, right_button(game));
        for (int i = 0; i < interval; ++i) {
            app_game_update(game);
        }
    }
}

static void quit(app_game_handle_t game)
{
    app_game_toggle_pause(game);
    app_game_press(game, APP_GAME_BUTTON_TURN);
}

static void goals_are_chosen_before_the_start(void)
{
    app_game_handle_t game = new_game(3, 1);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_MODES && app_game_read(game).row == APP_GAME_MODE_CHALLENGE);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int i = 1; i < 2 * (APP_GAME_TARGET_COUNT + 1); ++i) {
        CHECK(app_game_read(game).phase == APP_GAME_TARGETS);
        CHECK(app_game_read(game).row == i % (APP_GAME_TARGET_COUNT + 1));
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    for (int i = 0; i < APP_GAME_TARGET_COUNT; ++i) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_press(game, APP_GAME_BUTTON_CLIMB);  /* back */
    CHECK(app_game_read(game).phase == APP_GAME_MODES && app_game_read(game).row == APP_GAME_MODE_CHALLENGE);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    (void)app_game_take_events(game);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING && state.settings.target == 2 && state.goal == 600);
    CHECK(state.lives == 0 && state.candle == 0 && state.race_ticks == 0);
    CHECK(app_game_take_events(game) == (APP_GAME_EVENT_MENU | APP_GAME_EVENT_START | APP_GAME_EVENT_SETTING));
    app_game_destroy(&game);
}

static void five_goals_end_the_race(void)
{
    for (uint8_t target = 0; target < APP_GAME_TARGET_COUNT; ++target) {
        app_game_handle_t game = playing(target);
        const uint32_t goal = 200U * (target + 1U);
        CHECK(app_game_read(game).goal == goal);
        race_to(game, goal - 1, 6);
        CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
        (void)app_game_take_events(game);
        app_game_press(game, right_button(game));
        const app_game_snapshot_t state = app_game_read(game);
        CHECK(state.phase == APP_GAME_OVER && state.cause == APP_GAME_CAUSE_ARRIVED && state.score == goal);
        CHECK(state.race_ticks == (goal - 1) * 6 && state.new_best);
        CHECK(state.records[target].steps == goal && state.records[target].ticks == (goal - 1) * 6);
        CHECK((app_game_take_events(game) & (APP_GAME_EVENT_OVER | APP_GAME_EVENT_NEW_BEST)) ==
              (APP_GAME_EVENT_OVER | APP_GAME_EVENT_NEW_BEST));
        app_game_destroy(&game);
    }
}

static void the_clock_starts_with_the_first_climb_and_the_water_stays(void)
{
    app_game_handle_t game = playing(0);
    run(game, 5);
    CHECK(app_game_read(game).race_ticks == 0);
    climb(game, 1);
    const float gap = app_game_read(game).gap;
    run(game, 60);
    CHECK(app_game_read(game).race_ticks == 60 * HZ && app_game_read(game).phase == APP_GAME_PLAYING);
    CHECK(app_game_read(game).gap == gap && app_game_read(game).wave == APP_GAME_WAVE_CALM);
    app_game_destroy(&game);
}

static void a_miss_costs_two_seconds(void)
{
    app_game_handle_t game = playing(0);
    climb(game, 12);
    (void)app_game_take_events(game);
    const app_game_snapshot_t before = app_game_read(game);
    const app_game_button_t button = right_button(game);
    fall(game);
    app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING && state.score == 12 && state.facing == before.facing);
    CHECK(state.stun_ticks == STUN_TICKS && app_game_take_events(game) == APP_GAME_EVENT_STUMBLED);
    for (int i = 0; i < STUN_TICKS; ++i) {
        app_game_press(game, button);
        CHECK(app_game_read(game).score == 12);
        app_game_update(game);
    }
    state = app_game_read(game);
    CHECK(state.stun_ticks == 0 && state.race_ticks == before.race_ticks + STUN_TICKS);
    app_game_press(game, button);
    CHECK(app_game_read(game).score == 13);
    app_game_destroy(&game);
}

static void a_wrong_first_button_starts_the_clock(void)
{
    app_game_handle_t game = playing(0);
    fall(game);
    run(game, 2);
    CHECK(app_game_read(game).stun_ticks == 0 && app_game_read(game).race_ticks == STUN_TICKS);
    climb(game, 1);
    quit(game);
    CHECK(app_game_read(game).records[0].steps == 1 && app_game_read(game).records[0].ticks == STUN_TICKS);
    app_game_destroy(&game);
}

static void any_number_of_misses_is_allowed(void)
{
    app_game_handle_t game = playing(0);
    climb(game, 2);
    for (int i = 0; i < 10; ++i) {
        fall(game);
        run(game, 2);
    }
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING && app_game_read(game).race_ticks == 20 * HZ);
    app_game_destroy(&game);
}

static void the_course_of_a_goal_never_changes(void)
{
    app_game_handle_t a = new_game(3, 0), b = new_game(99, 0), other = new_game(3, 1);
    begin(a);
    begin(b);
    begin(other);
    int different = 0;
    for (uint32_t step = 0; step < 190; ++step) {
        int32_t x = 0, y = 0, z = 0;
        CHECK(app_game_step_column(a, step + 1, &x) && app_game_step_column(b, step + 1, &y));
        CHECK(app_game_step_column(other, step + 1, &z));
        CHECK(x == y);
        different += x != z;
        climb(a, 1);
        climb(b, 1);
        climb(other, 1);
    }
    CHECK(different > 50);
    app_game_destroy(&a);
    app_game_destroy(&b);
    app_game_destroy(&other);
}

static void higher_then_faster_runs_are_kept(void)
{
    app_game_handle_t game = playing(0);
    static const struct {
        uint32_t steps;
        int interval;
        bool best;
    } RUNS[] = {
        {30, 6, true}, {29, 3, false}, {30, 7, false}, {30, 5, true}, {80, 20, true},
        {200, 15, true}, {199, 4, false}, {200, 16, false}, {200, 9, true},
    };
    for (size_t i = 0; i < sizeof(RUNS) / sizeof(RUNS[0]); ++i) {
        const app_game_run_t before = app_game_read(game).records[0];
        race_to(game, RUNS[i].steps, RUNS[i].interval);
        if (app_game_read(game).phase == APP_GAME_PLAYING) {
            quit(game);
            CHECK(app_game_read(game).cause == APP_GAME_CAUSE_QUIT);
        }
        const app_game_snapshot_t state = app_game_read(game);
        CHECK(state.phase == APP_GAME_OVER && state.new_best == RUNS[i].best);
        CHECK(!(app_game_take_events(game) & APP_GAME_EVENT_NEW_BEST) == !RUNS[i].best);
        CHECK(state.rival.steps == before.steps && state.rival.ticks == before.ticks);
        const uint32_t time = (RUNS[i].steps - 1) * (uint32_t)RUNS[i].interval;
        if (RUNS[i].best) {
            CHECK(state.records[0].steps == RUNS[i].steps && state.records[0].ticks == time);
        } else {
            CHECK(state.records[0].steps == before.steps && state.records[0].ticks == before.ticks);
        }
        CHECK(state.race_ticks == time);
        again(game);
    }
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.records[1].steps == 0 && state.bests[0] == 1 && state.bests[1] == 2 && state.lantern_best == 4);
    app_game_destroy(&game);
}

static void quitting_needs_a_pause_and_a_climb_to_count(void)
{
    app_game_handle_t game = playing(0);
    app_game_toggle_pause(game);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING && app_game_read(game).paused);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_OVER && !state.paused && !state.new_best && state.records[0].steps == 0);
    again(game);
    climb(game, 5);
    app_game_toggle_pause(game);
    app_game_set_module(game, false);  /* a touch gives up just as well */
    app_game_press(game, APP_GAME_BUTTON_TURN);
    CHECK(app_game_read(game).phase == APP_GAME_OVER && app_game_read(game).score == 5);
    app_game_destroy(&game);
}

/* Repeat the recorded run exactly: ghost and player move in the same ticks. */
static void the_ghost_repeats_the_best_run(void)
{
    static uint32_t heights[4000];
    app_game_handle_t game = playing(0);
    CHECK(app_game_read(game).rival.steps == 0 && app_game_read(game).ghost_step == 0);
    uint32_t length = 0;
    for (int round = 0; round < 2; ++round) {
        CHECK(app_game_read(game).ghost_step == 0);
        uint32_t tick = 0;
        for (; app_game_read(game).phase == APP_GAME_PLAYING && tick < 4000; ++tick) {
            if (tick == 100) {
                fall(game);
            } else if (tick % (tick < 600 ? 9 : 5) == 0) {
                app_game_press(game, right_button(game));
            }
            app_game_update(game);
            const app_game_snapshot_t state = app_game_read(game);
            if (round == 0) {
                heights[tick] = state.score;
            } else {
                CHECK(state.score == heights[tick]);
                CHECK(state.phase == APP_GAME_OVER || state.ghost_step == heights[tick]);
            }
        }
        CHECK(round == 0 || tick == length);
        length = tick;
        CHECK(app_game_read(game).cause == APP_GAME_CAUSE_ARRIVED);
        CHECK(app_game_read(game).new_best == (round == 0));
        again(game);
    }
    /* It runs its own race whatever the player does, and rests at its goal. */
    climb(game, 1);
    run(game, 10);
    CHECK(app_game_read(game).ghost_step == heights[10 * HZ - 1] && app_game_read(game).score == 1);
    run(game, 60);
    CHECK(app_game_read(game).ghost_step == 200);
    app_game_destroy(&game);
}

static void a_pause_stops_the_clock_and_the_ghost(void)
{
    app_game_handle_t game = playing(0);
    race_to(game, 200, 6);
    again(game);
    race_to(game, 20, 8);
    const app_game_snapshot_t before = app_game_read(game);
    app_game_toggle_pause(game);
    run(game, 9);
    app_game_toggle_pause(game);
    run(game, 2.9f);
    app_game_set_module(game, false);
    run(game, 9);
    const app_game_snapshot_t after = app_game_read(game);
    CHECK(before.ghost_step > 20 && after.ghost_step == before.ghost_step && after.race_ticks == before.race_ticks);
    app_game_destroy(&game);
}

static void runs_can_be_stored_and_loaded(void)
{
    app_game_handle_t game = playing(1);
    race_to(game, 400, 7);
    uint32_t steps = 0;
    const uint16_t *ticks = app_game_best_run(game, 1, &steps);
    CHECK(ticks && steps == 400 && ticks[0] == 0 && ticks[1] == 7 && ticks[399] == 7);
    app_game_handle_t later = new_game(8, 1);
    CHECK(app_game_load_run(later, 1, ticks, steps));
    app_game_snapshot_t state = app_game_read(later);
    CHECK(state.records[1].steps == 400 && state.records[1].ticks == 399 * 7 && state.best == 400);
    begin(later);
    climb(later, 1);
    run(later, 10);
    CHECK(app_game_read(later).ghost_step == 600 / 7 + 1);

    CHECK(app_game_best_run(later, 0, &steps) == NULL && steps == 0);
    CHECK(app_game_best_run(later, 9, &steps) == NULL && app_game_best_run(NULL, 0, &steps) == NULL);
    CHECK(!app_game_load_run(later, 0, ticks, 201) && !app_game_load_run(later, 5, ticks, 1));
    CHECK(!app_game_load_run(later, 0, NULL, 3) && !app_game_load_run(later, 0, ticks, 0));
    CHECK(app_game_read(later).records[0].steps == 0);
    app_game_destroy(&later);
    app_game_destroy(&game);
}

static void a_very_slow_step_does_not_wrap(void)
{
    app_game_handle_t game = playing(0);
    climb(game, 1);
    for (int i = 0; i < 70000; ++i) {
        app_game_update(game);
    }
    climb(game, 1);
    quit(game);
    uint32_t steps = 0;
    const uint16_t *ticks = app_game_best_run(game, 0, &steps);
    CHECK(steps == 2 && ticks && ticks[1] == UINT16_MAX);
    CHECK(app_game_read(game).records[0].ticks == UINT16_MAX);
    app_game_destroy(&game);
}

/* Only a race can be given up; the other modes keep ignoring buttons in a pause. */
static void other_modes_keep_their_pause(void)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {.seed = 3, .tick_hz = HZ, .settings = {.mode = APP_GAME_MODE_LANTERN, .target = 99}};
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    CHECK(app_game_read(game).settings.target == 0);
    begin(game);
    climb(game, 3);
    CHECK(app_game_read(game).goal == 0 && app_game_read(game).race_ticks == 0);
    quit(game);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING && app_game_read(game).paused);
    app_game_destroy(&game);
}

int main(void)
{
    goals_are_chosen_before_the_start();
    five_goals_end_the_race();
    the_clock_starts_with_the_first_climb_and_the_water_stays();
    a_miss_costs_two_seconds();
    a_wrong_first_button_starts_the_clock();
    any_number_of_misses_is_allowed();
    the_course_of_a_goal_never_changes();
    higher_then_faster_runs_are_kept();
    quitting_needs_a_pause_and_a_climb_to_count();
    the_ghost_repeats_the_best_run();
    a_pause_stops_the_clock_and_the_ghost();
    runs_can_be_stored_and_loaded();
    a_very_slow_step_does_not_wrap();
    other_modes_keep_their_pause();
    return check_report("challenge mode");
}
