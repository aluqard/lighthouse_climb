// SPDX-License-Identifier: Apache-2.0
/* Battery, settings and floor sign drawing. With a directory argument also writes the
 * screens there as raw RGB565, 480 x 480. */
#include <string.h>
#include "app_gfx.h"
#include "screens.h"

static uint16_t s_other[H][W];

static void screens(app_game_view_handle_t view, app_game_handle_t game)
{
    /* Title: the battery sits in the top right corner. */
    show(view, game, (app_game_view_battery_t) {.known = false, .percent = 5}, "title_unknown");
    CHECK(count(ALARM, 330, 14, 470, 42) == 0 && count(WHITE, 330, 14, 470, 42) < 10);
    show(view, game, (app_game_view_battery_t) {.known = true, .percent = 82}, "title_82");
    const int most = count(WHITE, 366, 20, 392, 36);
    show(view, game, (app_game_view_battery_t) {.known = true, .percent = 40}, "title_40");
    const int less = count(WHITE, 366, 20, 392, 36);
    CHECK(most > less + 60 && less > 60);
    CHECK(count_flame_like(330, 14, 470, 42) == 0);
    show(view, game, (app_game_view_battery_t) {.known = true, .percent = 100}, "title_100");
    int gap = 0, widest = 0; /* empty columns between the battery's tip and the number */
    for (int x = 370; x < 456; ++x) {
        gap = count(WHITE, x, 22, x + 1, 35) ? 0 : gap + 1;
        widest = gap > widest ? gap : widest;
    }
    CHECK(widest >= 7);
    show(view, game, (app_game_view_battery_t) {.known = true, .percent = 15}, "title_15");
    CHECK(count(ALARM, 330, 14, 470, 42) > 60);
    show(view, game, (app_game_view_battery_t) {.known = true, .percent = 16}, "title_16");
    CHECK(count(ALARM, 330, 14, 470, 42) == 0);
    show(view, game, (app_game_view_battery_t) {.known = true, .charging = true, .percent = 12}, "title_charging");
    CHECK(count(ALARM, 330, 14, 470, 42) == 0 && count(MINT, 330, 14, 470, 42) > 60);
    CHECK(count_flame_like(330, 14, 470, 42) > 40);

    /* Settings: a frame marks the selected row, the bars follow the value. */
    const app_game_view_battery_t battery = {.known = true, .charging = true, .percent = 12};
    app_game_press(game, APP_GAME_BUTTON_TURN);
    for (int item = 0; item < APP_GAME_SETTINGS_ROWS; ++item) {
        show(view, game, battery, "settings");
        for (int row = 0; row < APP_GAME_SETTINGS_ROWS; ++row) {
            const int top = 86 + 62 * row;
            CHECK((count(FLAME, 100, top, 150, top + 3) == 150) == (row == item));
        }
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_press(game, APP_GAME_BUTTON_TURN);
    for (int i = 0; i <= APP_GAME_LEVELS; ++i) {
        char name[32];
        const int volume = app_game_read(game).settings.volume;
        snprintf(name, sizeof(name), "settings_volume_%d", volume);
        show(view, game, battery, name);
        for (int bar = 0; bar < APP_GAME_LEVELS; ++bar) {
            CHECK((s_pixels[189][203 + 34 * bar] == FLAME) == (bar < volume));
            CHECK((s_pixels[238][203 + 34 * bar] == FLAME) == (bar < 2));
        }
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
    }
}

static app_game_handle_t new_game(void)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = APP_GAME_VIEW_TICK_HZ, .settings = {.volume = 3, .brightness = 2},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

/* The sign at the right edge shows exactly this number, in this color. */
static bool sign_reads(const char *number, uint32_t rgb)
{
    const app_gfx_t gfx = {&s_other[0][0], W, W, 0, H, ART_KOREAN};
    memset(s_other, 0, sizeof(s_other));
    app_gfx_text(&gfx, ART_FONT_HEAD, number, 441, 172, APP_GFX_CENTER, WHITE_RGB, APP_GFX_OPAQUE);
    int strokes = 0, right = 0, drawn = 0;
    for (int y = 152; y < 190; ++y) {
        for (int x = 412; x < 470; ++x) {
            strokes += s_other[y][x] == WHITE;
            drawn += s_pixels[y][x] == RGB565(rgb);
            right += s_other[y][x] == WHITE && s_pixels[y][x] == RGB565(rgb);
        }
    }
    return strokes > 40 && right == strokes && drawn == strokes;
}

static int bar_height(void)
{
    return count(FLAME, 468, 224, 469, 372);
}

static void floors(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game();
    begin(game);
    climb_to(view, game, 0);
    CHECK(sign_reads("1", WHITE_RGB) && !sign_reads("2", WHITE_RGB));
    const int empty = bar_height();
    climb_to(view, game, 25);
    const int half = bar_height();
    climb_to(view, game, 49);
    const int full = bar_height();
    CHECK(empty > 0 && half > empty + 50 && full > half + 50);
    CHECK(sign_reads("1", WHITE_RGB) && count(FLAME, 412, 148, 470, 218) == 0);
    /* The sign lights up on a new floor, for a few steps. */
    climb_to(view, game, 50);
    CHECK(sign_reads("2", INK_RGB) && count(FLAME, 412, 148, 470, 218) > 2000 && bar_height() < 20);
    climb_to(view, game, 53);
    CHECK(sign_reads("2", INK_RGB));
    climb_to(view, game, 54);
    CHECK(sign_reads("2", WHITE_RGB) && count(FLAME, 412, 148, 470, 218) == 0);
    climb_to(view, game, 99);
    CHECK(sign_reads("2", WHITE_RGB));
    climb_to(view, game, 110);
    CHECK(sign_reads("3", WHITE_RGB));
    climb_to(view, game, 560);
    CHECK(sign_reads("12", WHITE_RGB));
    app_game_destroy(&game);
}

static int moonlight(int left)
{
    int found = 0;
    for (int y = 160; y < 232; ++y) {
        for (int x = left; x < left + 70; ++x) {
            found += s_pixels[y][x] >> 11 > 20 && (s_pixels[y][x] >> 5 & 63) > 42;
        }
    }
    return found;
}

/* The tower would hide the moon at its place on the title. */
static void moon_steps_aside_for_the_tower(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game();
    for (int i = 0; i < 25; ++i) {
        show(view, game, NO_BATTERY, "title");
    }
    CHECK(moonlight(384) > 600 && moonlight(2) < 60);
    begin(game);
    climb_to(view, game, 2);
    CHECK(moonlight(2) > 600);
    app_game_destroy(&game);
}

/* Every pixel is drawn anew, whatever the buffer held, on every kind of screen. */
static void drawing_leaves_no_old_pixels(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game();
    int leftovers = 0;
    for (int tick = 0; tick < 420; ++tick) {
        if (tick == 15 || tick == 20 || (tick >= 90 && tick % 12 == 0 && app_game_read(game).phase == APP_GAME_PLAYING)) {
            app_game_press(game, APP_GAME_BUTTON_CLIMB);  /* menu, start, then climb until a turn ends the game */
        }
        app_game_set_module(game, tick < 340 || tick > 380);
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
        memset(s_pixels, 0x00, sizeof(s_pixels));
        memset(s_other, 0xFF, sizeof(s_other));
        app_game_view_draw(view, &s_pixels[0][0], W);
        app_game_view_draw(view, &s_other[0][0], W);
        leftovers += memcmp(s_pixels, s_other, sizeof(s_pixels)) != 0;
    }
    CHECK(app_game_read(game).phase == APP_GAME_OVER && leftovers == 0);
    show(view, game, NO_BATTERY, "over");
    app_game_destroy(&game);
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    app_game_handle_t game = NULL;
    app_game_view_handle_t view = NULL;
    const app_game_config_t config = {
        .seed = 1, .tick_hz = APP_GAME_VIEW_TICK_HZ, .best = {0, 6, 0},
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 2},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK && app_game_view_create(&view));
    if (view) {
        screens(view, game);
        floors(view);
        moon_steps_aside_for_the_tower(view);
        drawing_leaves_no_old_pixels(view);
    }
    app_game_view_destroy(&view);
    app_game_destroy(&game);
    return check_report("screens");
}
