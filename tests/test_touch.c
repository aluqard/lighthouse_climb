// SPDX-License-Identifier: Apache-2.0
/* Playing without the button module: what a touch means on every screen, and what
 * the screens say about it. With a directory argument also writes them there. */
#include <string.h>
#include "screens.h"

enum { LEFT = 110, RIGHT = 370, KEYS = 440, SCENE = HZ };

static app_game_handle_t new_game(app_game_mode_t mode, app_game_difficulty_t difficulty)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = HZ, .lantern_best = 5,
        .settings = {.difficulty = difficulty, .volume = 3, .brightness = 2, .mode = mode},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    app_game_set_module(game, false);
    return game;
}

static void pass(app_game_view_handle_t view, app_game_handle_t game, int ticks)
{
    for (int i = 0; i < ticks; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
}

/* As the runtime does it. */
static app_game_view_touch_kind_t touch(app_game_view_handle_t view, app_game_handle_t game, int x, int y)
{
    const app_game_view_touch_t found = app_game_view_touch(view, x, y);
    switch (found.kind) {
    case APP_GAME_VIEW_TOUCH_TURN:
        app_game_press(game, APP_GAME_BUTTON_TURN);
        break;
    case APP_GAME_VIEW_TOUCH_CLIMB:
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
        break;
    case APP_GAME_VIEW_TOUCH_ROW:
        app_game_pick(game, found.row);
        break;
    case APP_GAME_VIEW_TOUCH_RESUME:
        app_game_toggle_pause(game);
        break;
    default:
        break;
    }
    pass(view, game, 1);
    return found.kind;
}

static app_game_phase_t phase(app_game_handle_t game)
{
    return app_game_read(game).phase;
}

static void menus_are_touched_directly(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    pass(view, game, 1);
    CHECK(touch(view, game, 240, 200) == APP_GAME_VIEW_TOUCH_NOTHING && phase(game) == APP_GAME_TITLE);
    touch(view, game, LEFT, KEYS);
    CHECK(phase(game) == APP_GAME_SETTINGS);
    CHECK(touch(view, game, 240, 40) == APP_GAME_VIEW_TOUCH_NOTHING);
    touch(view, game, 300, 86 + 62 + 28);
    CHECK(app_game_read(game).item == APP_GAME_ITEM_VOLUME && app_game_read(game).settings.volume == 4);
    touch(view, game, 300, 86 + 28);
    CHECK(app_game_read(game).settings.difficulty == APP_GAME_ROUGH);
    touch(view, game, LEFT, KEYS);
    CHECK(app_game_read(game).item == APP_GAME_ITEM_VOLUME);   /* the drawn keys work too */
    touch(view, game, RIGHT, KEYS);
    CHECK(app_game_read(game).settings.volume == 5);
    touch(view, game, 60, 86 + 4 * 62 + 28);
    CHECK(phase(game) == APP_GAME_TITLE);

    touch(view, game, RIGHT, KEYS);
    CHECK(phase(game) == APP_GAME_MODES);
    touch(view, game, 200, 74 + 3 * 92 + 20);
    CHECK(phase(game) == APP_GAME_TITLE);
    touch(view, game, RIGHT, KEYS);
    touch(view, game, 200, 74 + 2 * 92 + 40);
    CHECK(phase(game) == APP_GAME_TARGETS);
    touch(view, game, 200, 72 + 5 * 55 + 20);
    CHECK(phase(game) == APP_GAME_MODES);
    touch(view, game, 200, 74 + 2 * 92 + 40);
    touch(view, game, 200, 72 + 2 * 55 + 20);
    CHECK(phase(game) == APP_GAME_PLAYING && app_game_read(game).goal == 600);
    app_game_destroy(&game);

    game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    pass(view, game, 1);
    touch(view, game, RIGHT, KEYS);
    touch(view, game, 200, 74 + 92 + 40);
    CHECK(phase(game) == APP_GAME_PLAYING && app_game_read(game).settings.mode == APP_GAME_MODE_LANTERN);
    app_game_destroy(&game);
}

static void picking_ignores_what_is_not_there(void)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    app_game_pick(game, 0);
    CHECK(phase(game) == APP_GAME_TITLE);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    app_game_pick(game, APP_GAME_SETTINGS_ROWS);
    CHECK(phase(game) == APP_GAME_SETTINGS && app_game_read(game).item == APP_GAME_ITEM_DIFFICULTY);
    app_game_pick(game, APP_GAME_SETTINGS_ROWS - 1);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_pick(game, APP_GAME_MODE_COUNT + 1);
    CHECK(phase(game) == APP_GAME_MODES);
    app_game_pick(game, APP_GAME_MODE_CLASSIC);
    CHECK(phase(game) == APP_GAME_PLAYING);
    app_game_pick(game, 0);
    CHECK(app_game_read(game).score == 0 && phase(game) == APP_GAME_PLAYING);
    app_game_destroy(&game);
}

static void either_half_of_the_screen_is_a_button(app_game_view_handle_t view)
{
    for (int mode = 0; mode < APP_GAME_MODE_COUNT; ++mode) {
        app_game_handle_t game = new_game((app_game_mode_t)mode, APP_GAME_NORMAL);
        begin(game);
        pass(view, game, 1);
        static const int HEIGHTS[] = {5, 240, 475};
        for (uint32_t i = 0; i < 30; ++i) {
            const bool turn = right_button(game) == APP_GAME_BUTTON_TURN;
            touch(view, game, turn ? (i % 2 ? 0 : 239) : (i % 2 ? 240 : 479), HEIGHTS[i % 3]);
            CHECK(app_game_read(game).score == i + 1);
        }
        app_game_destroy(&game);
    }
}

static void pauses_are_answered_by_touch(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    app_game_set_module(game, true);
    begin(game);
    climb(game, 3);
    pass(view, game, 1);
    app_game_set_module(game, false);
    pass(view, game, 1);
    CHECK(app_game_read(game).unplugged && app_game_read(game).paused);
    CHECK(touch(view, game, 60, 240) == APP_GAME_VIEW_TOUCH_RESUME);
    CHECK(!app_game_read(game).paused && !app_game_read(game).unplugged && app_game_read(game).countdown_ticks > 2 * HZ);
    pass(view, game, 3 * HZ);
    const uint32_t score = app_game_read(game).score;
    touch(view, game, right_button(game) == APP_GAME_BUTTON_TURN ? LEFT : RIGHT, 240);
    CHECK(app_game_read(game).score == score + 1);
    app_game_set_module(game, true);   /* time to move the hands to the buttons */
    CHECK(!app_game_read(game).paused && app_game_read(game).countdown_ticks == 3 * HZ);
    app_game_set_module(game, false);

    app_game_menu(game);
    pass(view, game, HZ);
    CHECK(touch(view, game, 240, 40) == APP_GAME_VIEW_TOUCH_NOTHING && app_game_read(game).settings_open);
    touch(view, game, 300, 86 + 28);
    CHECK(app_game_read(game).settings.volume == 4 && app_game_read(game).settings_open);
    touch(view, game, 300, 86 + 4 * 62 + 28);
    CHECK(!app_game_read(game).settings_open && !app_game_read(game).paused && phase(game) == APP_GAME_PLAYING);
    app_game_menu(game);
    pass(view, game, HZ);
    touch(view, game, 100, 86 + 3 * 62 + 28);
    CHECK(phase(game) == APP_GAME_TITLE);
    app_game_destroy(&game);

    game = new_game(APP_GAME_MODE_CHALLENGE, APP_GAME_NORMAL);
    begin(game);
    climb(game, 2);
    app_game_toggle_pause(game);
    pass(view, game, 1);
    touch(view, game, RIGHT, KEYS);
    CHECK(phase(game) == APP_GAME_PLAYING && !app_game_read(game).paused);
    app_game_toggle_pause(game);
    pass(view, game, 1);
    touch(view, game, LEFT, KEYS);
    CHECK(phase(game) == APP_GAME_OVER && app_game_read(game).cause == APP_GAME_CAUSE_QUIT);
    app_game_destroy(&game);
}

static void results_answer_on_their_keys_only(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    begin(game);
    fall(game);
    pass(view, game, SCENE);
    CHECK(touch(view, game, RIGHT, 240) == APP_GAME_VIEW_TOUCH_NOTHING && phase(game) == APP_GAME_OVER);
    touch(view, game, RIGHT, KEYS);
    CHECK(phase(game) == APP_GAME_PLAYING);
    fall(game);
    pass(view, game, SCENE);
    touch(view, game, LEFT, KEYS);
    CHECK(phase(game) == APP_GAME_TITLE);
    app_game_destroy(&game);
}

static int keys_drawn(void)
{
    return (count(MINT, 40, 410, 100, 470) > 300) | (count(FLAME, 380, 410, 440, 470) > 300) << 1;
}

static int same_pixels(const uint16_t *other, int top, int bottom)
{
    return memcmp(&s_pixels[top][0], other + top * W, (size_t)(bottom - top) * W * sizeof(uint16_t)) == 0;
}

static void screens_say_that_touch_works(app_game_view_handle_t view)
{
    static uint16_t with_module[H * W];
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_NORMAL);
    app_game_set_module(game, true);
    show(view, game, NO_BATTERY, "title_module");
    memcpy(with_module, s_pixels, sizeof(with_module));
    app_game_set_module(game, false);
    show(view, game, NO_BATTERY, "title_touch");
    CHECK(!same_pixels(with_module, 112, 140) && same_pixels(with_module, 40, 76) && keys_drawn() == 3);
    begin(game);
    show(view, game, NO_BATTERY, "start_touch");
    CHECK(keys_drawn() == 3 && count(WHITE, 60, 370, 420, 406) > 200);
    climb_to(view, game, 3);
    show(view, game, NO_BATTERY, "play_touch");
    CHECK(keys_drawn() == 0 && count(WHITE, 60, 370, 420, 406) < 50);
    app_game_set_module(game, true);
    app_game_set_module(game, false);
    show(view, game, NO_BATTERY, "unplugged");
    CHECK(count(WHITE, 100, 185, 380, 225) > 400);
    app_game_destroy(&game);
}

/* There is no LED to show the way, so the drawn key does. */
static void gentle_games_draw_the_right_key(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC, APP_GAME_GENTLE);
    begin(game);
    int seen[2] = {0};
    for (uint32_t i = 1; i < 12; ++i) {
        climb_to(view, game, i);
        show(view, game, NO_BATTERY, i == 5 ? "gentle_touch" : "gentle");
        const app_game_button_t next = right_button(game);
        CHECK(keys_drawn() == (next == APP_GAME_BUTTON_TURN ? 1 : 2));
        ++seen[next];
    }
    CHECK(seen[0] && seen[1]);
    app_game_set_module(game, true);
    pass(view, game, 3 * HZ + 1);
    show(view, game, NO_BATTERY, "gentle_module");
    CHECK(keys_drawn() == 0);
    app_game_destroy(&game);
}

/* Pixels of a rectangle that differ from an earlier picture. */
static int changed(const uint16_t *other, int left, int top, int right, int bottom)
{
    int found = 0;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            found += s_pixels[y][x] != other[y * W + x];
        }
    }
    return found;
}

/* The same moment of the same game, drawn from scratch. */
static app_game_handle_t draw_moment(app_game_view_handle_t *view, app_game_mode_t mode, bool module, const char *name)
{
    app_game_handle_t game = new_game(mode, APP_GAME_NORMAL);
    app_game_set_module(game, module);
    app_game_view_destroy(view);
    CHECK(app_game_view_create(view));
    begin(game);
    climb_to(*view, game, 6);
    show(*view, game, NO_BATTERY, name);
    return game;
}

static void the_places_to_touch_are_tinted(void)
{
    enum { PAD = 210 * 80 };
    static uint16_t plain[H * W], tinted[H * W];
    app_game_view_handle_t view = NULL;
    for (int mode = 0; mode < APP_GAME_MODE_COUNT; ++mode) {
        app_game_handle_t game = draw_moment(&view, (app_game_mode_t)mode, true, "no_pads");
        memcpy(plain, s_pixels, sizeof(plain));
        app_game_destroy(&game);
        char name[16];
        snprintf(name, sizeof(name), "pads_%d", mode);
        game = draw_moment(&view, (app_game_mode_t)mode, false, name);
        CHECK(changed(plain, 16, 320, 226, 400) > PAD * 9 / 10 && changed(plain, 254, 320, 464, 400) > PAD * 9 / 10);
        CHECK(changed(plain, 0, 0, W, 300) == 0);   /* the way up stays clear */
        memcpy(tinted, s_pixels, sizeof(tinted));

        (void)app_game_view_touch(view, LEFT, 200);
        show(view, game, NO_BATTERY, "pad_touched");
        CHECK(changed(tinted, 16, 320, 70, 400) > 54 * 80 * 9 / 10 && changed(tinted, 420, 320, 464, 400) == 0);
        pass(view, game, 20);
        show(view, game, NO_BATTERY, "pad_released");
        CHECK(changed(tinted, 16, 320, 70, 400) < 54 * 80 / 10);

        app_game_toggle_pause(game);
        show(view, game, NO_BATTERY, "pads_paused");
        CHECK(changed(tinted, 16, 320, 70, 400) > 54 * 80 * 9 / 10);   /* a pause takes a touch anywhere */
        app_game_destroy(&game);
    }
    app_game_view_destroy(&view);
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    picking_ignores_what_is_not_there();
    the_places_to_touch_are_tinted();
    app_game_view_handle_t view = NULL;
    CHECK(app_game_view_create(&view));
    if (view) {
        menus_are_touched_directly(view);
        either_half_of_the_screen_is_a_button(view);
        pauses_are_answered_by_touch(view);
        results_answer_on_their_keys_only(view);
        screens_say_that_touch_works(view);
        gentle_games_draw_the_right_key(view);
    }
    app_game_view_destroy(&view);
    return check_report("touch");
}
