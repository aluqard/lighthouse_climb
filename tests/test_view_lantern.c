// SPDX-License-Identifier: Apache-2.0
/* Mode menu and lantern mode drawing. With a directory argument also writes the
 * screens there as raw RGB565, 480 x 480. */
#include <string.h>
#include "screens.h"

static uint16_t s_other[H][W];

static app_game_handle_t new_game(app_game_mode_t mode)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = APP_GAME_VIEW_TICK_HZ, .best = {0, 210, 0}, .lantern_best = 187,
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 3, .brightness = 2, .mode = mode},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static void pass(app_game_view_handle_t view, app_game_handle_t game, int ticks)
{
    for (int i = 0; i < ticks; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
}

/* Pixels near a color; sprites are only nearly exact. */
static int count_like(uint32_t rgb, int left, int top, int right, int bottom)
{
    int found = 0;
    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            const int r = s_pixels[y][x] >> 11, g = s_pixels[y][x] >> 5 & 63, b = s_pixels[y][x] & 31;
            const int dr = r - (int)(rgb >> 19 & 31), dg = (g - (int)(rgb >> 10 & 63)) / 2, db = b - (int)(rgb >> 3 & 31);
            found += dr * dr + dg * dg + db * db <= 9;
        }
    }
    return found;
}

static int hearts(void)
{
    return count_like(0xFF6B6B, 4, 12, 102, 40);
}

static int gauge(uint16_t color)
{
    return count(color, 8, 52, 94, 53);
}

/* The panel's corners are rounded with a radius of 60 pixels. */
static int hearts_near_the_corner(void)
{
    enum { CORNER = 60, CLEARANCE = 5 };
    int found = 0;
    for (int y = 0; y < CORNER; ++y) {
        for (int x = 0; x < CORNER; ++x) {
            const int dx = CORNER - x, dy = CORNER - y;
            if (dx * dx + dy * dy > (CORNER - CLEARANCE) * (CORNER - CLEARANCE)) {
                found += count_like(0xFF6B6B, x, y, x + 1, y + 1) + count(FLAME, x, y, x + 1, y + 1);
            }
        }
    }
    return found;
}

/* Tops of the steps well above Wick, in both sky palettes used here. */
static int far_steps(void)
{
    return count_like(0xF28FA2, 80, 140, 400, 215);
}

static void the_menu_frames_the_selected_row(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int row = 0; row <= APP_GAME_MODE_COUNT; ++row) {
        char name[24];
        snprintf(name, sizeof(name), "modes_%d", row);
        show(view, game, NO_BATTERY, name);
        for (int other = 0; other <= APP_GAME_MODE_COUNT; ++other) {
            const int top = 74 + 92 * other;
            CHECK((count(FLAME, 100, top, 150, top + 3) == 150) == (other == row));
        }
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    app_game_destroy(&game);
}

static void only_the_lantern_mode_shows_lives_and_light(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_CLASSIC);
    begin(game);
    climb_to(view, game, 3);
    CHECK(hearts() == 0 && gauge(FLAME) == 0);
    app_game_destroy(&game);

    game = new_game(APP_GAME_MODE_LANTERN);
    begin(game);
    climb_to(view, game, 3);
    const int three = hearts(), full = gauge(FLAME);
    CHECK(three > 300 && full > 45 && gauge(ALARM) == 0);
    CHECK(hearts_near_the_corner() == 0);
    fall(game);
    show(view, game, NO_BATTERY, "life_lost");
    CHECK(count(ALARM, 130, 80, 350, 112) > 1500);
    pass(view, game, 70);
    show(view, game, NO_BATTERY, "two_lives");
    const int two = hearts();
    CHECK(two > three / 2 && two < three * 4 / 5 && count(ALARM, 130, 80, 350, 112) == 0);
    app_game_destroy(&game);
}

/* Keep Wick just ahead of the water so that only time passes. */
static void burn_down_to(app_game_view_handle_t view, app_game_handle_t game, float light)
{
    while (app_game_read(game).light > light && app_game_read(game).phase == APP_GAME_PLAYING) {
        if (app_game_read(game).gap < 3 && app_game_read(game).score + 1 < app_game_read(game).candle) {
            climb(game, 1);
        }
        pass(view, game, 1);
    }
    CHECK(app_game_read(game).lives == 3);
}

static void a_dim_lantern_hides_far_steps_until_the_candle(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN);
    begin(game);
    climb_to(view, game, 4);
    const int bright = far_steps(), long_gauge = gauge(FLAME);
    burn_down_to(view, game, .5f);
    show(view, game, NO_BATTERY, "half");
    CHECK(gauge(FLAME) > 15 && gauge(FLAME) < long_gauge * 3 / 5 + 3);
    burn_down_to(view, game, .15f);
    show(view, game, NO_BATTERY, "dim");
    CHECK(bright > 150 && far_steps() < bright / 8);
    CHECK(gauge(FLAME) == 0 && gauge(ALARM) > 3);

    /* The candle itself shines through the dark. */
    const int unlit = count_like(0xFFF3DC, 80, 100, 400, 260);
    climb(game, app_game_read(game).candle - app_game_read(game).score - 4);
    pass(view, game, 20);
    show(view, game, NO_BATTERY, "candle_ahead");
    CHECK(count_like(0xFFF3DC, 80, 100, 400, 260) > unlit + 60);

    climb(game, 3);
    pass(view, game, 10);
    show(view, game, NO_BATTERY, "before_pickup");
    const int before = count_like(0xFFC247, 60, 118, 420, 420);
    climb(game, 1);
    pass(view, game, 8);
    show(view, game, NO_BATTERY, "pickup_early");
    CHECK(count_like(0xFFC247, 60, 118, 420, 420) > before + 300);
    pass(view, game, 12);
    show(view, game, NO_BATTERY, "pickup_middle");
    pass(view, game, 14);
    show(view, game, NO_BATTERY, "pickup_late");
    pass(view, game, 40);
    show(view, game, NO_BATTERY, "pickup_over");
    CHECK(far_steps() > bright / 2 && gauge(FLAME) > 45 && gauge(ALARM) == 0);
    app_game_destroy(&game);
}

static void wick_blinks_after_a_miss(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN);
    begin(game);
    climb_to(view, game, 6);
    const int solid = count_like(0xE5533D, 80, 250, 400, 350);
    fall(game);
    int least = solid, most = 0;
    for (int i = 0; i < 40; ++i) {
        show(view, game, NO_BATTERY, i == 9 ? "stumble" : "blink");
        const int body = count_like(0xE5533D, 80, 250, 400, 350);
        least = body < least ? body : least;
        most = body > most ? body : most;
    }
    CHECK(solid > 100 && least < solid / 4 && most > solid * 3 / 4);
    app_game_destroy(&game);
}

static void a_healed_life_is_announced(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN);
    begin(game);
    climb(game, 50);
    fall(game);
    pass(view, game, 70);
    climb(game, 50);
    pass(view, game, 10);
    show(view, game, NO_BATTERY, "life_up");
    CHECK(count(MINT, 120, 80, 360, 112) > 1500);
    pass(view, game, 100);
    show(view, game, NO_BATTERY, "stage_3");
    CHECK(count(MINT, 120, 80, 360, 112) == 0);
    app_game_destroy(&game);
}

/* Every pixel is drawn anew: menu, play, pickup, stumbles and the end. */
static void drawing_leaves_no_old_pixels(app_game_view_handle_t view)
{
    app_game_handle_t game = new_game(APP_GAME_MODE_LANTERN);
    int leftovers = 0;
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int tick = 0; tick < 1200; ++tick) {
        if (tick == 20) {
            begin(game);
        } else if (tick > 20 && tick < 320 && tick % 6 == 0 && !app_game_read(game).stun_ticks) {
            climb(game, 1);
        }
        pass(view, game, 1);
        memset(s_pixels, 0x00, sizeof(s_pixels));
        memset(s_other, 0xFF, sizeof(s_other));
        app_game_view_draw(view, &s_pixels[0][0], W);
        app_game_view_draw(view, &s_other[0][0], W);
        leftovers += memcmp(s_pixels, s_other, sizeof(s_pixels)) != 0;
    }
    CHECK(app_game_read(game).phase == APP_GAME_OVER && app_game_read(game).score > 44 && leftovers == 0);
    show(view, game, NO_BATTERY, "lantern_over");
    app_game_destroy(&game);
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    app_game_view_handle_t view = NULL;
    CHECK(app_game_view_create(&view));
    if (view) {
        the_menu_frames_the_selected_row(view);
        only_the_lantern_mode_shows_lives_and_light(view);
        a_dim_lantern_hides_far_steps_until_the_candle(view);
        wick_blinks_after_a_miss(view);
        a_healed_life_is_announced(view);
        drawing_leaves_no_old_pixels(view);
    }
    app_game_view_destroy(&view);
    return check_report("lantern screens");
}
