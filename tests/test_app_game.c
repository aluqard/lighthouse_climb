// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include <stddef.h>
#include "player.h"

static app_game_handle_t new_game(uint32_t seed, uint32_t best)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = seed, .tick_hz = HZ, .best = {40, best, 7},
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 4},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static app_game_handle_t playing(uint32_t seed, uint32_t best)
{
    app_game_handle_t game = new_game(seed, best);
    begin(game);
    return game;
}

static void create_rejects_bad_arguments(void)
{
    app_game_handle_t game = (app_game_handle_t)&s_checks;
    const app_game_config_t no_rate = {.seed = 1};
    CHECK(app_game_create(NULL, &game) == APP_GAME_INVALID_ARGUMENT && game == NULL);
    CHECK(app_game_create(&no_rate, &game) == APP_GAME_INVALID_ARGUMENT && game == NULL);
    CHECK(app_game_create(&no_rate, NULL) == APP_GAME_INVALID_ARGUMENT);
    app_game_destroy(&game);
    app_game_destroy(NULL);
    CHECK(app_game_read(NULL).score == 0);
}

/* Open the settings on a row. */
static void open_settings(app_game_handle_t game, app_game_item_t item)
{
    app_game_press(game, APP_GAME_BUTTON_TURN);
    for (int i = 0; i < APP_GAME_SETTINGS_ROWS && app_game_read(game).item != item; ++i) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    CHECK(app_game_read(game).phase == APP_GAME_SETTINGS && app_game_read(game).item == item);
    (void)app_game_take_events(game);
}

static void settings_open_walk_and_close(void)
{
    app_game_handle_t game = new_game(1, 0);
    for (int round = 0; round < 2; ++round) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
        CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
        for (int i = 0; i < 2 * APP_GAME_SETTINGS_ROWS; ++i) {
            CHECK(app_game_read(game).phase == APP_GAME_SETTINGS);
            app_game_press(game, APP_GAME_BUTTON_TURN);
            CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
        }
        for (int i = 0; app_game_read(game).item != APP_GAME_ITEM_BACK && i < APP_GAME_ITEM_COUNT; ++i) {
            app_game_press(game, APP_GAME_BUTTON_TURN);
        }
        (void)app_game_take_events(game);
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
        CHECK(app_game_read(game).phase == APP_GAME_TITLE);
        CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
    }
    app_game_destroy(&game);
}

static void volume_and_brightness_step_and_wrap(void)
{
    app_game_handle_t game = new_game(1, 0);
    open_settings(game, APP_GAME_ITEM_VOLUME);
    static const uint8_t VOLUMES[] = {4, 5, 0, 1};
    for (size_t i = 0; i < sizeof(VOLUMES); ++i) {
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
        CHECK(app_game_read(game).settings.volume == VOLUMES[i]);
        CHECK(app_game_take_events(game) == APP_GAME_EVENT_SETTING);
    }
    app_game_press(game, APP_GAME_BUTTON_TURN);
    static const uint8_t LEVELS[] = {5, 1, 2};
    for (size_t i = 0; i < sizeof(LEVELS); ++i) {
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
        CHECK(app_game_read(game).settings.brightness == LEVELS[i]);
    }
    CHECK(app_game_read(game).settings.volume == 1);
    app_game_destroy(&game);
}

static void the_language_goes_round(void)
{
    app_game_handle_t game = new_game(1, 0);
    open_settings(game, APP_GAME_ITEM_LANGUAGE);
    CHECK(app_game_read(game).settings.language == APP_GAME_KOREAN);
    static const app_game_language_t ORDER[] = {
        APP_GAME_ENGLISH, APP_GAME_CHINESE, APP_GAME_JAPANESE, APP_GAME_KOREAN
    };
    for (size_t i = 0; i < sizeof(ORDER) / sizeof(ORDER[0]); ++i) {
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
        CHECK(app_game_read(game).settings.language == ORDER[i]);
        CHECK(app_game_take_events(game) == APP_GAME_EVENT_SETTING);
    }
    app_game_press(game, APP_GAME_BUTTON_TURN);
    CHECK(app_game_read(game).item == APP_GAME_ITEM_BACK);
    app_game_destroy(&game);
}

static void each_difficulty_keeps_its_own_best(void)
{
    app_game_handle_t game = new_game(1, 312);
    CHECK(app_game_read(game).best == 312);
    open_settings(game, APP_GAME_ITEM_DIFFICULTY);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).settings.difficulty == APP_GAME_ROUGH && app_game_read(game).best == 7);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_SETTING);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).settings.difficulty == APP_GAME_GENTLE && app_game_read(game).best == 40);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int i = 0; app_game_read(game).item != APP_GAME_ITEM_BACK && i < APP_GAME_ITEM_COUNT; ++i) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    begin(game);
    climb(game, 9);
    fall(game);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.new_best && state.best == 9);
    CHECK(state.bests[APP_GAME_GENTLE] == 40 && state.bests[APP_GAME_NORMAL] == 312 && state.bests[APP_GAME_ROUGH] == 9);
    app_game_destroy(&game);
}

static void damaged_settings_become_the_default(void)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 1, .tick_hz = HZ, .best = {1, 2, 3},
        .settings = {.difficulty = (app_game_difficulty_t)9, .volume = 200, .brightness = 0,
                     .language = (app_game_language_t)77},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.settings.difficulty == APP_GAME_NORMAL && state.best == 2);
    CHECK(state.settings.volume == APP_GAME_LEVELS && state.settings.brightness == APP_GAME_LEVELS);
    CHECK(state.settings.language == APP_GAME_KOREAN);
    app_game_destroy(&game);
}

static void settings_work_without_the_module(void)
{
    app_game_handle_t game = new_game(1, 0);
    open_settings(game, APP_GAME_ITEM_VOLUME);
    app_game_set_module(game, false);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    app_game_set_module(game, true);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_SETTINGS && state.item == APP_GAME_ITEM_BRIGHTNESS);
    CHECK(state.settings.volume == 4 && state.countdown_ticks == 0 && !state.paused);
    app_game_destroy(&game);
}

static void title_shows_the_best_and_starts(void)
{
    app_game_handle_t game = new_game(1, 312);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    CHECK(app_game_read(game).best == 312);
    begin(game);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
    CHECK(app_game_read(game).score == 0);
    CHECK(app_game_take_events(game) == (APP_GAME_EVENT_MENU | APP_GAME_EVENT_START));
    CHECK(app_game_take_events(game) == 0);
    app_game_destroy(&game);
}

static void climbing_the_stairs_scores(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 30);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
    CHECK(app_game_read(game).score == 30);
    app_game_destroy(&game);
}

static void turn_button_flips_and_climbs(void)
{
    app_game_handle_t game = playing(1, 0);
    for (int i = 0; i < 20 && right_button(game) == APP_GAME_BUTTON_CLIMB; ++i) {
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
    }
    const app_game_snapshot_t before = app_game_read(game);
    (void)app_game_take_events(game);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    const app_game_snapshot_t after = app_game_read(game);
    CHECK(after.facing == -before.facing);
    CHECK(after.score == before.score + 1);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_TURN);
    app_game_destroy(&game);
}

static void wrong_direction_falls(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 12);
    (void)app_game_take_events(game);
    fall(game);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_OVER);
    CHECK(state.cause == APP_GAME_CAUSE_FELL);
    CHECK(state.score == 12);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_OVER);
    app_game_destroy(&game);
}

static void tide_waits_for_the_first_climb(void)
{
    app_game_handle_t game = playing(1, 0);
    const float gap = app_game_read(game).gap;
    run(game, 30);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING);
    CHECK(app_game_read(game).gap == gap);
    climb(game, 1);
    run(game, 1);
    CHECK(app_game_read(game).gap < gap + 1);
    app_game_destroy(&game);
}

static void tide_catches_an_idle_player(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 1);
    run(game, 10);
    CHECK(app_game_read(game).phase == APP_GAME_OVER);
    CHECK(app_game_read(game).cause == APP_GAME_CAUSE_TIDE);
    CHECK(app_game_read(game).score == 1);
    app_game_destroy(&game);
}

static void lead_over_the_tide_is_capped(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 45);
    CHECK(app_game_read(game).gap == APP_GAME_MAX_GAP);
    app_game_destroy(&game);
}

static void tide_speeds_up_with_height(void)
{
    /* Steps per second at 0, 100 and 300 steps. */
    static const float SPEEDS[APP_GAME_DIFFICULTY_COUNT][3] = {{1.1f, 2.1f, 3.2f}, {1.5f, 2.8f, 4.2f}, {2, 3.6f, 5.5f}};
    static const uint32_t HEIGHTS[] = {0, 100, 300};
    for (int difficulty = 0; difficulty < APP_GAME_DIFFICULTY_COUNT; ++difficulty) {
        for (int i = 0; i < 3; ++i) {
            const float speed = app_game_tide_speed((app_game_difficulty_t)difficulty, HEIGHTS[i]);
            CHECK(fabsf(speed - SPEEDS[difficulty][i]) < .051f);
        }
    }
    CHECK(fabsf(app_game_tide_speed(APP_GAME_NORMAL, 500) - 4.92f) < .02f);
    CHECK(app_game_tide_speed(APP_GAME_NORMAL, 100000) <= 5.5f);
}

static void tide_rises_at_the_stated_speed(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 20);
    const float gap = app_game_read(game).gap;
    run(game, 1);
    CHECK(fabsf(gap - app_game_read(game).gap - app_game_tide_speed(APP_GAME_NORMAL, 20)) < .02f);
    app_game_destroy(&game);
}

/* Step in time with the water so the lead stays put, and watch the wave. */
static void big_wave_warns_surges_and_ebbs(app_game_difficulty_t difficulty, float surge)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {.seed = 4, .tick_hz = HZ, .settings = {.difficulty = difficulty, .brightness = 1}};
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    begin(game);
    climb(game, 1); /* the water waits for the first climb */
    uint32_t first = 0;
    int ticks[4] = {0};
    float rise[4] = {0};
    app_game_wave_t previous = APP_GAME_WAVE_CALM;
    for (int i = 0; i < HZ * 120 && !(first && previous == APP_GAME_WAVE_CALM); ++i) {
        if (app_game_read(game).gap < 5) {
            climb(game, 1);
        }
        const app_game_snapshot_t before = app_game_read(game);
        app_game_update(game);
        const app_game_snapshot_t after = app_game_read(game);
        if (before.wave != APP_GAME_WAVE_CALM && before.wave == after.wave) {
            rise[before.wave] += (before.gap - after.gap) / app_game_tide_speed(difficulty, before.score);
            ++ticks[before.wave];
        }
        if (!first && after.wave == APP_GAME_WAVE_WARNING) {
            first = after.score;
            CHECK(app_game_take_events(game) & APP_GAME_EVENT_WAVE);
        }
        CHECK(after.wave == previous || after.wave == (previous + 1) % 4);
        previous = after.wave;
    }
    CHECK(first >= 60 && first <= 90);
    CHECK(fabsf((float)ticks[APP_GAME_WAVE_SURGE] / HZ - 3) < .1f);
    CHECK(fabsf((float)ticks[APP_GAME_WAVE_EBB] / HZ - 4) < .1f);
    CHECK(ticks[APP_GAME_WAVE_WARNING] > HZ / 2);
    CHECK(fabsf(rise[APP_GAME_WAVE_WARNING] * HZ / ticks[APP_GAME_WAVE_WARNING] - 1) < .02f);
    CHECK(fabsf(rise[APP_GAME_WAVE_SURGE] * HZ / ticks[APP_GAME_WAVE_SURGE] - surge) < .02f);
    CHECK(fabsf(rise[APP_GAME_WAVE_EBB] * HZ / ticks[APP_GAME_WAVE_EBB] - .7f) < .02f);
    app_game_destroy(&game);
}

static void beacon_pushes_the_tide_back(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, APP_GAME_BEACON_STEPS - 1);
    while (app_game_read(game).gap > 3) {
        app_game_update(game);
    }
    (void)app_game_take_events(game);
    const float gap = app_game_read(game).gap;
    climb(game, 1);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_BEACON);
    CHECK(fabsf(app_game_read(game).gap - (gap + 1 + 4)) < .001f);
    app_game_destroy(&game);
}

static void game_over_ignores_mashing_then_restarts(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 5);
    fall(game);
    run(game, .5f);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    CHECK(app_game_read(game).phase == APP_GAME_OVER);
    run(game, .2f);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.phase == APP_GAME_PLAYING);
    CHECK(state.score == 0 && state.facing == 1 && !state.tide_running);
    CHECK(state.cause == APP_GAME_CAUSE_NONE);
    app_game_destroy(&game);
}

static void game_over_turn_button_returns_to_title(void)
{
    app_game_handle_t game = playing(1, 0);
    fall(game);
    run(game, 1);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    app_game_destroy(&game);
}

static void best_only_moves_up(void)
{
    app_game_handle_t game = playing(1, 10);
    climb(game, 12);
    CHECK(app_game_read(game).best == 10);
    (void)app_game_take_events(game);
    fall(game);
    CHECK(app_game_read(game).best == 12 && app_game_read(game).new_best);
    CHECK(app_game_take_events(game) & APP_GAME_EVENT_NEW_BEST);
    run(game, 1);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    climb(game, 12);
    fall(game);
    CHECK(app_game_read(game).best == 12 && !app_game_read(game).new_best);
    CHECK(!(app_game_take_events(game) & APP_GAME_EVENT_NEW_BEST));
    app_game_destroy(&game);
}

static void pause_freezes_then_counts_down(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 5);
    app_game_toggle_pause(game);
    const app_game_snapshot_t before = app_game_read(game);
    CHECK(before.paused);
    run(game, 20);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).score == before.score && app_game_read(game).gap == before.gap);
    app_game_toggle_pause(game);
    CHECK(!app_game_read(game).paused && app_game_read(game).countdown_ticks == 3 * HZ);
    run(game, 2.9f);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).score == before.score && app_game_read(game).gap == before.gap);
    run(game, .5f);
    CHECK(app_game_read(game).countdown_ticks == 0 && app_game_read(game).gap < before.gap);
    app_game_destroy(&game);
}

static void losing_the_module_pauses_until_it_returns(void)
{
    app_game_handle_t game = playing(1, 0);
    climb(game, 5);
    const app_game_snapshot_t before = app_game_read(game);
    app_game_set_module(game, false);
    run(game, 60);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    CHECK(app_game_read(game).phase == APP_GAME_PLAYING && app_game_read(game).paused && app_game_read(game).unplugged);
    CHECK(app_game_read(game).score == before.score && app_game_read(game).gap == before.gap);
    app_game_set_module(game, true);
    app_game_set_module(game, true);
    CHECK(!app_game_read(game).paused && !app_game_read(game).unplugged);
    CHECK(app_game_read(game).countdown_ticks == 3 * HZ);
    run(game, 3.5f);
    CHECK(app_game_read(game).gap < before.gap);
    app_game_destroy(&game);
}

static void module_on_title_changes_nothing(void)
{
    app_game_handle_t game = new_game(1, 0);
    app_game_set_module(game, false);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE && !app_game_read(game).paused);
    app_game_set_module(game, true);
    CHECK(app_game_read(game).countdown_ticks == 0);
    begin(game);
    app_game_destroy(&game);
}

static void step_window_is_bounded(void)
{
    app_game_handle_t game = playing(1, 0);
    int32_t column = 99;
    CHECK(app_game_step_column(game, 0, &column) && column == 0);
    CHECK(!app_game_step_column(game, APP_GAME_STEPS_AHEAD + 1, &column));
    climb(game, 200);
    CHECK(app_game_step_column(game, 200 - APP_GAME_STEPS_BEHIND, &column));
    CHECK(app_game_step_column(game, 200 + APP_GAME_STEPS_AHEAD, &column));
    CHECK(!app_game_step_column(game, 200 - APP_GAME_STEPS_BEHIND - 1, &column));
    app_game_destroy(&game);
}

static void games_differ_but_replays_match(void)
{
    app_game_handle_t a = playing(9, 0), b = playing(9, 0);
    int32_t first[17], again = 0;
    for (uint32_t i = 0; i <= 16; ++i) {
        CHECK(app_game_step_column(a, i, &first[i]) && app_game_step_column(b, i, &again));
        CHECK(first[i] == again);
    }
    int different = 0;
    for (int round = 0; round < 5; ++round) {
        fall(a);
        run(a, 1);
        app_game_press(a, APP_GAME_BUTTON_CLIMB);
        CHECK(app_game_step_column(a, 16, &again));
        different += again != first[16];
    }
    CHECK(different > 0);
    app_game_destroy(&a);
    app_game_destroy(&b);
}

static app_game_handle_t new_game_at(app_game_difficulty_t difficulty)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 9, .tick_hz = HZ, .settings = {.difficulty = difficulty, .volume = 3, .brightness = 4},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static void gentle_games_hint_the_right_button(void)
{
    app_game_handle_t game = new_game_at(APP_GAME_GENTLE);
    app_game_button_t hint;
    CHECK(!app_game_hint(game, &hint));  /* title */
    begin(game);
    int seen[2] = {0};
    for (int i = 0; i < 200; ++i) {
        const bool given = app_game_hint(game, &hint);
        CHECK(given && hint == right_button(game));
        if (!given) {
            break;
        }
        ++seen[hint];
        app_game_press(game, hint);
        CHECK(app_game_read(game).score == (uint32_t)i + 1);
    }
    CHECK(seen[0] > 0 && seen[1] > 0);
    fall(game);
    CHECK(app_game_read(game).phase == APP_GAME_OVER && !app_game_hint(game, &hint));
    CHECK(!app_game_hint(NULL, &hint) && !app_game_hint(game, NULL));
    app_game_destroy(&game);
}

/* A press would be ignored, so asking for one would mislead. */
static void a_frozen_game_gives_no_hint(void)
{
    app_game_handle_t game = new_game_at(APP_GAME_GENTLE);
    app_game_button_t hint;
    begin(game);
    climb(game, 3);
    CHECK(app_game_hint(game, &hint));
    app_game_toggle_pause(game);
    CHECK(!app_game_hint(game, &hint));
    app_game_toggle_pause(game);
    CHECK(app_game_read(game).countdown_ticks > 0 && !app_game_hint(game, &hint));
    run(game, 3.1f);
    CHECK(app_game_hint(game, &hint));
    app_game_set_module(game, false);
    CHECK(!app_game_hint(game, &hint));
    app_game_destroy(&game);
}

static void harder_games_give_no_hint(void)
{
    for (int difficulty = APP_GAME_NORMAL; difficulty < APP_GAME_DIFFICULTY_COUNT; ++difficulty) {
        app_game_handle_t game = new_game_at((app_game_difficulty_t)difficulty);
        app_game_button_t hint;
        begin(game);
        climb(game, 3);
        CHECK(app_game_read(game).phase == APP_GAME_PLAYING && !app_game_hint(game, &hint));
        app_game_destroy(&game);
    }
}

int main(void)
{
    create_rejects_bad_arguments();
    title_shows_the_best_and_starts();
    settings_open_walk_and_close();
    volume_and_brightness_step_and_wrap();
    the_language_goes_round();
    each_difficulty_keeps_its_own_best();
    damaged_settings_become_the_default();
    settings_work_without_the_module();
    climbing_the_stairs_scores();
    turn_button_flips_and_climbs();
    wrong_direction_falls();
    tide_waits_for_the_first_climb();
    tide_catches_an_idle_player();
    lead_over_the_tide_is_capped();
    tide_speeds_up_with_height();
    tide_rises_at_the_stated_speed();
    big_wave_warns_surges_and_ebbs(APP_GAME_GENTLE, 1.2f);
    big_wave_warns_surges_and_ebbs(APP_GAME_NORMAL, 1.35f);
    big_wave_warns_surges_and_ebbs(APP_GAME_ROUGH, 1.5f);
    beacon_pushes_the_tide_back();
    game_over_ignores_mashing_then_restarts();
    game_over_turn_button_returns_to_title();
    best_only_moves_up();
    pause_freezes_then_counts_down();
    losing_the_module_pauses_until_it_returns();
    module_on_title_changes_nothing();
    step_window_is_bounded();
    games_differ_but_replays_match();
    gentle_games_hint_the_right_button();
    a_frozen_game_gives_no_hint();
    harder_games_give_no_hint();
    return check_report("game rules");
}
