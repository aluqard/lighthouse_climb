// SPDX-License-Identifier: Apache-2.0
/* Goal menu, race and result drawing. With a directory argument also writes the
 * screens there as raw RGB565, 480 x 480. */
#include <string.h>
#include "screens.h"

static uint16_t s_other[H][W];
enum { BAR_X = 460, BAR_TOP = 236, BAR_HEIGHT = 170 };

static app_game_handle_t new_game(uint8_t target)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = APP_GAME_VIEW_TICK_HZ, .best = {0, 210, 0}, .lantern_best = 187,
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 2,
                     .mode = APP_GAME_MODE_CHALLENGE, .target = target},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

/* A best run with a climb every `interval` ticks. */
static void load(app_game_handle_t game, uint8_t target, uint32_t steps, uint16_t interval)
{
    static uint16_t ticks[1000];
    for (uint32_t i = 0; i < steps; ++i) {
        ticks[i] = i ? interval : 0;
    }
    CHECK(app_game_load_run(game, target, ticks, steps));
}

static void pass(app_game_view_handle_t view, app_game_handle_t game, int ticks)
{
    for (int i = 0; i < ticks; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
}

static void climb_on(app_game_view_handle_t view, app_game_handle_t game, uint32_t steps, int interval)
{
    for (uint32_t i = 0; i < steps && app_game_read(game).phase == APP_GAME_PLAYING; ++i) {
        climb(game, 1);
        pass(view, game, interval);
    }
}

/* Row of the middle of a dot on the race bar, -1 = none. Only full dots count. */
static int dot(uint16_t color, int offset)
{
    int first = -1, last = -1;
    for (int y = BAR_TOP - 12; y < BAR_TOP + BAR_HEIGHT + 12; ++y) {
        if (s_pixels[y][BAR_X + offset] == color) {
            first = first < 0 ? y : first;
            last = y;
        }
    }
    return first < 0 ? -1 : (first + last) / 2;
}

static int me(void)
{
    return dot(FLAME, 5);
}

static int ghost(void)
{
    return dot(RGB565(0xC9D4FFU), 5);
}

static int row_of(uint32_t step, uint32_t goal)
{
    return BAR_TOP + BAR_HEIGHT - (int)(BAR_HEIGHT * step / goal);
}

static bool near(int a, int b)
{
    return a >= 0 && a - b <= 2 && b - a <= 2;
}

static void the_goal_menu_frames_the_selected_row(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(0);
    load(game, 0, 200, 11);
    load(game, 1, 143, 12);
    show(view, game, NO_BATTERY, "title_challenge");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    show(view, game, NO_BATTERY, "modes_challenge");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int row = 0; row <= APP_GAME_TARGET_COUNT; ++row) {
        char name[24];
        snprintf(name, sizeof(name), "targets_%d", row);
        show(view, game, NO_BATTERY, name);
        for (int other = 0; other <= APP_GAME_TARGET_COUNT; ++other) {
            const int top = 72 + 55 * other;
            CHECK((count(FLAME, 100, top, 150, top + 3) == 150) == (other == row));
        }
        /* Only finished and unfinished runs are written in the record color. */
        CHECK(count(FLAME, 300, 80, 440, 115) > 40 && count(FLAME, 300, 135, 440, 170) > 40);
        CHECK(count(FLAME, 300, 190, 440, 225) == 0);
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_destroy(&game);
}

static void the_bar_shows_both_runners(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(1);
    load(game, 1, 400, 8);
    begin(game);
    climb_on(view, game, 40, 20);
    app_game_snapshot_t state = app_game_read(game);
    CHECK(state.ghost_step > 90 && state.score == 40);
    show(view, game, NO_BATTERY, "ghost_far");
    CHECK(near(me(), row_of(state.score, 400)) && near(ghost(), row_of(state.ghost_step, 400)));
    CHECK(ghost() < me() - 5);
    climb_on(view, game, 160, 2);
    state = app_game_read(game);
    CHECK(state.score == 200 && state.ghost_step < 150);
    show(view, game, NO_BATTERY, "ghost_behind");
    CHECK(near(me(), row_of(state.score, 400)) && near(ghost(), row_of(state.ghost_step, 400)));
    app_game_destroy(&game);

    game = new_game(1);
    begin(game);
    climb_on(view, game, 40, 6);
    show(view, game, NO_BATTERY, "no_ghost");
    CHECK(ghost() < 0 && near(me(), row_of(40, 400)));
    app_game_destroy(&game);
}

/* The same moment with and without a ghost differs on the stairs only if it is near. */
static int ghost_on_stairs(app_game_view_handle_t view, uint16_t interval, const char *name)
{
    app_game_handle_t with = new_game(0), without = new_game(0);
    load(with, 0, 200, interval);
    static uint16_t kept[H][W];
    begin(without);
    climb_on(view, without, 30, 8);
    show(view, without, NO_BATTERY, "alone");
    memcpy(kept, s_pixels, sizeof(kept));
    begin(with);
    climb_on(view, with, 30, 8);
    show(view, with, NO_BATTERY, name);
    int different = 0;
    for (int y = 120; y < 400; ++y) {
        for (int x = 80; x < 400; ++x) {
            different += s_pixels[y][x] != kept[y][x];
        }
    }
    app_game_destroy(&with);
    app_game_destroy(&without);
    return different;
}

static void the_ghost_climbs_beside_wick_until_out_of_sight(app_game_view_handle_t view)
{
    CHECK(ghost_on_stairs(view, 7, "ghost_near") > 500);
    CHECK(ghost_on_stairs(view, 4, "ghost_gone") == 0);
}

static void a_stumble_is_announced(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(0);
    begin(game);
    climb_on(view, game, 10, 8);
    fall(game);
    pass(view, game, 100);
    show(view, game, NO_BATTERY, "race_stumble");
    CHECK(count(ALARM, 130, 80, 350, 112) > 1000);
    pass(view, game, 25);
    show(view, game, NO_BATTERY, "race_goes_on");
    CHECK(count(ALARM, 130, 80, 350, 112) == 0);
    app_game_toggle_pause(game);
    show(view, game, NO_BATTERY, "race_paused");
    CHECK(count(MINT, 40, 410, 100, 470) > 300);
    app_game_destroy(&game);
}

static void the_stairs_end_at_the_goal(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(0);
    begin(game);
    climb_on(view, game, 197, 6);
    show(view, game, NO_BATTERY, "before_goal");
    int above = 0;
    for (int y = 120; y < 145; ++y) {  /* steps 201 and up would be here, in the kelp color */
        for (int x = 80; x < 400; ++x) {
            above += s_pixels[y][x] == RGB565(0x8FE0B4U);
        }
    }
    CHECK(above == 0);
    app_game_destroy(&game);
}

static void results(app_game_view_handle_t view)
{
    static const struct {
        uint32_t rival;     /* steps of the best run */
        uint16_t rival_interval;
        uint32_t steps;
        const char *name;
        uint16_t pill;      /* color of the comparison */
    } CASES[] = {
        {200, 9, 200, "result_faster", MINT}, {200, 5, 200, "result_slower", RGB565(0xFF8A80U)},
        {0, 0, 200, "result_first", MINT}, {150, 9, 200, "result_first_arrival", MINT},
        {200, 9, 60, "result_quit", RGB565(0xC9D4FFU)},
    };
    for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); ++i) {
        app_game_handle_t game = new_game(0);
        if (CASES[i].rival) {
            load(game, 0, CASES[i].rival, CASES[i].rival_interval);
        }
        begin(game);
        climb_on(view, game, CASES[i].steps, 7);
        if (app_game_read(game).phase == APP_GAME_PLAYING) {
            app_game_toggle_pause(game);
            app_game_press(game, APP_GAME_BUTTON_TURN);
        }
        CHECK(app_game_read(game).phase == APP_GAME_OVER);
        pass(view, game, 90);
        show(view, game, NO_BATTERY, CASES[i].name);
        CHECK(count(CASES[i].pill, 110, 366, 370, 402) > 60);
        app_game_destroy(&game);
    }
}

static void drawing_leaves_no_old_pixels(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(0);
    load(game, 0, 200, 5);
    int leftovers = 0;
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int tick = 0; tick < 1300; ++tick) {
        if (tick == 20) {
            app_game_press(game, APP_GAME_BUTTON_CLIMB);
        } else if (tick == 40) {
            app_game_press(game, APP_GAME_BUTTON_CLIMB);
        } else if (tick == 300) {
            fall(game);
        } else if (tick > 40 && tick % 5 == 0 && app_game_read(game).phase == APP_GAME_PLAYING &&
                   !app_game_read(game).stun_ticks) {
            climb(game, 1);
        }
        pass(view, game, 1);
        memset(s_pixels, 0x00, sizeof(s_pixels));
        memset(s_other, 0xFF, sizeof(s_other));
        app_game_view_draw(view, &s_pixels[0][0], W);
        app_game_view_draw(view, &s_other[0][0], W);
        leftovers += memcmp(s_pixels, s_other, sizeof(s_pixels)) != 0;
    }
    CHECK(app_game_read(game).cause == APP_GAME_CAUSE_ARRIVED && leftovers == 0);
    app_game_destroy(&game);
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    app_game_view_handle_t view = NULL;
    CHECK(app_game_view_create(&view));
    if (view) {
        the_goal_menu_frames_the_selected_row(view);
        the_bar_shows_both_runners(view);
        the_ghost_climbs_beside_wick_until_out_of_sight(view);
        a_stumble_is_announced(view);
        the_stairs_end_at_the_goal(view);
        results(view);
        drawing_leaves_no_old_pixels(view);
    }
    app_game_view_destroy(&view);
    return check_report("challenge screens");
}
