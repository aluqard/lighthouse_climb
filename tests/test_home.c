// SPDX-License-Identifier: Apache-2.0
/* The menu button: the settings, which during a game also lead to the title.
 * With a directory argument also writes the screens there. */
#include <string.h>
#include "screens.h"

enum { GUARD = HZ * 6 / 10 + 1 };

static app_game_handle_t new_game(app_game_mode_t mode)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = HZ, .best = {0, 5, 0}, .lantern_best = 5,
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 2, .mode = mode},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static void updates(app_game_handle_t game, int ticks)
{
    for (int i = 0; i < ticks; ++i) {
        app_game_update(game);
    }
}

/* Walk down to a row of the open settings and use it. */
static void use(app_game_handle_t game, app_game_item_t item)
{
    for (int i = 0; i < APP_GAME_SETTINGS_ROWS && app_game_read(game).item != item; ++i) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    CHECK(app_game_read(game).item == item);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
}

static app_game_handle_t opened(app_game_mode_t mode, uint32_t steps)
{
    app_game_handle_t game = new_game(mode);
    begin(game);
    climb(game, steps);
    (void)app_game_take_events(game);
    app_game_menu(game);
    return game;
}

static void menus_and_results_lead_to_the_title(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CHALLENGE);
    app_game_menu(game);
    CHECK(app_game_read(game).phase == APP_GAME_SETTINGS && app_game_read(game).item == APP_GAME_ITEM_DIFFICULTY);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
    app_game_menu(game);
    static const struct {
        app_game_button_t presses[2];
        int count;
        app_game_phase_t phase;
    } MENUS[] = {
        {{APP_GAME_BUTTON_TURN}, 1, APP_GAME_SETTINGS}, {{APP_GAME_BUTTON_CLIMB}, 1, APP_GAME_MODES},
        {{APP_GAME_BUTTON_CLIMB, APP_GAME_BUTTON_CLIMB}, 2, APP_GAME_TARGETS},
    };
    for (size_t i = 0; i < sizeof(MENUS) / sizeof(MENUS[0]); ++i) {
        for (int press = 0; press < MENUS[i].count; ++press) {
            app_game_press(game, MENUS[i].presses[press]);
        }
        CHECK(app_game_read(game).phase == MENUS[i].phase);
        (void)app_game_take_events(game);
        app_game_menu(game);
        CHECK(app_game_read(game).phase == APP_GAME_TITLE && app_game_take_events(game) == APP_GAME_EVENT_MENU);
    }
    app_game_destroy(&game);

    game = new_game(APP_GAME_MODE_CLASSIC);
    begin(game);
    fall(game);
    CHECK(app_game_read(game).phase == APP_GAME_OVER);
    app_game_menu(game);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    app_game_destroy(&game);
}

static void a_running_game_stops_for_the_settings(void)
{
    app_game_handle_t game = opened(APP_GAME_MODE_CLASSIC, 3);
    const app_game_snapshot_t before = app_game_read(game);
    CHECK(before.phase == APP_GAME_PLAYING && before.settings_open && before.paused);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_MENU);
    updates(game, 5 * HZ);
    CHECK(app_game_read(game).gap == before.gap && app_game_read(game).score == 3);
    app_game_toggle_pause(game);  /* a touch beside the rows changes nothing */
    CHECK(app_game_read(game).settings_open && app_game_read(game).paused);
    app_game_destroy(&game);
}

static void the_rows_fit_the_moment(void)
{
    /* Records belong to a difficulty, so it cannot change during a game. */
    static const app_game_item_t OUTSIDE[] = {
        APP_GAME_ITEM_DIFFICULTY, APP_GAME_ITEM_VOLUME, APP_GAME_ITEM_BRIGHTNESS, APP_GAME_ITEM_LANGUAGE,
        APP_GAME_ITEM_BACK
    }, INSIDE[] = {
        APP_GAME_ITEM_VOLUME, APP_GAME_ITEM_BRIGHTNESS, APP_GAME_ITEM_LANGUAGE, APP_GAME_ITEM_LEAVE,
        APP_GAME_ITEM_BACK
    };
    _Static_assert(sizeof(OUTSIDE) / sizeof(OUTSIDE[0]) == APP_GAME_SETTINGS_ROWS, "every row is listed");
    for (int inside = 0; inside < 2; ++inside) {
        app_game_handle_t game = inside ? opened(APP_GAME_MODE_CLASSIC, 3) : new_game(APP_GAME_MODE_CLASSIC);
        if (!inside) {
            app_game_menu(game);
        }
        updates(game, GUARD);
        for (int i = 0; i < 2 * APP_GAME_SETTINGS_ROWS; ++i) {
            const app_game_snapshot_t state = app_game_read(game);
            const uint8_t row = (uint8_t)(i % APP_GAME_SETTINGS_ROWS);
            CHECK(state.item == (inside ? INSIDE : OUTSIDE)[row]);
            CHECK(app_game_settings_item(&state, row) == state.item);
            app_game_press(game, APP_GAME_BUTTON_TURN);
        }
        app_game_destroy(&game);
    }
}

static void settings_change_during_a_game(void)
{
    app_game_handle_t game = opened(APP_GAME_MODE_CLASSIC, 3);
    updates(game, GUARD);
    (void)app_game_take_events(game);
    use(game, APP_GAME_ITEM_VOLUME);
    CHECK(app_game_take_events(game) == APP_GAME_EVENT_SETTING);
    use(game, APP_GAME_ITEM_BRIGHTNESS);
    use(game, APP_GAME_ITEM_LANGUAGE);
    app_game_pick(game, 0);  /* a touch: volume */
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.settings.volume == 5 && state.settings.brightness == 3 && state.settings.language == APP_GAME_ENGLISH);
    CHECK(state.settings_open && state.paused && state.score == 3 && state.phase == APP_GAME_PLAYING);
    app_game_pick(game, APP_GAME_SETTINGS_ROWS);
    CHECK(app_game_read(game).settings_open);
    app_game_pick(game, 3);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    app_game_destroy(&game);
}

static void going_on_counts_down(void)
{
    for (int by_button = 0; by_button < 2; ++by_button) {
        app_game_handle_t game = opened(APP_GAME_MODE_CLASSIC, 3);
        updates(game, GUARD);
        if (by_button) {
            app_game_menu(game);
        } else {
            use(game, APP_GAME_ITEM_BACK);
        }
        const app_game_snapshot_t state = app_game_read(game);
        CHECK(!state.settings_open && !state.paused && state.countdown_ticks == 3 * HZ && state.score == 3);
        updates(game, 3 * HZ);
        climb(game, 1);
        CHECK(app_game_read(game).score == 4);
        app_game_destroy(&game);
    }
}

static void buttons_still_being_mashed_do_nothing(void)
{
    app_game_handle_t game = opened(APP_GAME_MODE_CLASSIC, 3);
    for (int i = 0; i < HZ / 2; ++i) {
        app_game_press(game, i % 2 ? APP_GAME_BUTTON_TURN : APP_GAME_BUTTON_CLIMB);
        app_game_pick(game, 3);
        app_game_menu(game);
        updates(game, 1);
    }
    const app_game_snapshot_t state = app_game_read(game);
    CHECK(state.settings_open && state.phase == APP_GAME_PLAYING);
    CHECK(state.settings.volume == 3 && state.item == APP_GAME_ITEM_VOLUME);
    app_game_destroy(&game);
}

static void leaving_keeps_a_new_best(void)
{
    for (int mode = 0; mode < APP_GAME_MODE_COUNT; ++mode) {
        for (uint32_t steps = 3; steps <= 8; steps += 5) {
            app_game_handle_t game = opened((app_game_mode_t)mode, steps);
            updates(game, GUARD);
            use(game, APP_GAME_ITEM_LEAVE);
            const app_game_snapshot_t state = app_game_read(game);
            const uint32_t events = app_game_take_events(game);
            const bool better = steps > 5 || mode == APP_GAME_MODE_CHALLENGE;  /* no run stored there */
            CHECK(state.phase == APP_GAME_TITLE && !state.settings_open && !state.paused);
            CHECK(state.best == (better ? steps : 5));
            CHECK(!(events & APP_GAME_EVENT_OVER) && !(events & APP_GAME_EVENT_NEW_BEST) == !better);
            begin(game);
            CHECK(app_game_read(game).score == 0 && !app_game_read(game).settings_open);
            app_game_destroy(&game);
        }
    }
}

static void a_paused_game_opens_them_too(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CHALLENGE);
    begin(game);
    climb(game, 2);
    app_game_toggle_pause(game);
    app_game_menu(game);
    updates(game, GUARD);
    CHECK(app_game_read(game).settings_open);
    use(game, APP_GAME_ITEM_LEAVE);  /* the title, not the result of giving up */
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);

    begin(game);
    app_game_set_module(game, false);
    app_game_menu(game);
    CHECK(app_game_read(game).settings_open);
    app_game_set_module(game, true);   /* the module does not close them */
    CHECK(app_game_read(game).settings_open && app_game_read(game).paused);
    app_game_set_module(game, false);
    updates(game, GUARD);
    use(game, APP_GAME_ITEM_LEAVE);
    CHECK(app_game_read(game).phase == APP_GAME_TITLE);
    app_game_destroy(&game);
}

static void the_settings_replace_the_stairs(app_game_view_handle_t view)
{
    static uint16_t before[H][W];
    for (int mode = 0; mode < APP_GAME_MODE_COUNT; ++mode) {
        app_game_handle_t game = new_game((app_game_mode_t)mode);
        begin(game);
        climb_to(view, game, 12);
        app_game_toggle_pause(game);
        show(view, game, NO_BATTERY, "pause");
        memcpy(before, s_pixels, sizeof(before));
        app_game_menu(game);
        updates(game, GUARD);
        for (int row = 0; row < APP_GAME_SETTINGS_ROWS; ++row) {
            char name[32];
            snprintf(name, sizeof(name), "ingame_%d_%d", mode, row);
            show(view, game, NO_BATTERY, name);
            for (int other = 0; other < APP_GAME_SETTINGS_ROWS; ++other) {
                const int top = 86 + 62 * other;
                CHECK((count(FLAME, 100, top, 150, top + 3) == 150) == (other == row));
            }
            CHECK(count(MINT, 40, 410, 100, 470) > 300 && count(FLAME, 380, 410, 440, 470) > 300);
            app_game_press(game, APP_GAME_BUTTON_TURN);
        }
        /* Volume first: three of five bars; the difficulty is not there. */
        CHECK(s_pixels[127][203 + 34 * 2] == FLAME && s_pixels[127][203 + 34 * 3] != FLAME);

        app_game_menu(game);
        app_game_toggle_pause(game);
        show(view, game, NO_BATTERY, "pause_again");
        int differing = 0;
        for (int y = 0; y < 400; ++y) {
            for (int x = 0; x < W; ++x) {
                const int change = (before[y][x] >> 5 & 63) - (s_pixels[y][x] >> 5 & 63);
                differing += change > 2 || change < -2;
            }
        }
        CHECK(differing < 50);  /* the stairs are back; the lantern flickers a little */
        app_game_destroy(&game);
    }
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    menus_and_results_lead_to_the_title();
    a_running_game_stops_for_the_settings();
    the_rows_fit_the_moment();
    settings_change_during_a_game();
    going_on_counts_down();
    buttons_still_being_mashed_do_nothing();
    leaving_keeps_a_new_best();
    a_paused_game_opens_them_too();
    app_game_view_handle_t view = NULL;
    CHECK(app_game_view_create(&view));
    if (view) {
        the_settings_replace_the_stairs(view);
    }
    app_game_view_destroy(&view);
    return check_report("menu button");
}
