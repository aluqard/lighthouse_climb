// SPDX-License-Identifier: Apache-2.0
/* Every language: glyphs, number places, room for the translations, and switching. With
 * a directory argument also writes the screens there as raw RGB565, 480 x 480. */
#include <string.h>
/* The view's private names first; screens.h has test versions of some of them. */
#include "app_view.h"
#undef FLAME
#undef MINT
#undef ALARM
#undef WHITE
#include "screens.h"

static const char *const CODES[APP_GAME_LANGUAGE_COUNT] = {"ko", "en", "zh", "ja"};

/* A text as drawn, with wide numbers in the places of a format. */
static void fill(char *out, size_t size, const char *format)
{
    size_t used = 0;
    while (*format && used + 8 < size) {
        const bool number = !strncmp(format, "%lu", 3), time = !strncmp(format, "%s", 2);
        if (number || time) {
            used += (size_t)snprintf(out + used, size - used, "%s", number ? "888" : "88:88.8");
            format += number ? 3 : 2;
        } else {
            out[used++] = *format++;
        }
    }
    out[used] = 0;
}

static void places(char *out, const char *format)
{
    for (; *format; ++format) {
        if (*format == '%') {
            *out++ = format[1];
        }
    }
    *out = 0;
}

static void every_character_has_a_glyph(void)
{
    for (int language = 0; language < APP_GAME_LANGUAGE_COUNT; ++language) {
        const app_gfx_t gfx = {.width = W, .language = (art_language_t)language};
        for (int text = 0; text < TEXT_COUNT; ++text) {
            char drawn[128];
            fill(drawn, sizeof(drawn), app_view_words(&gfx, text));
            CHECK(drawn[0] != 0);
            for (const char *cursor = drawn; *cursor;) {
                char glyph[5] = {0};
                int length = 1;
                while ((cursor[length] & 0xC0) == 0x80) {
                    ++length;
                }
                memcpy(glyph, cursor, (size_t)length);
                const bool known = app_gfx_text_width(&gfx, APP_VIEW_TEXTS[text].font, glyph) > 0;
                if (!known) {
                    printf("%s: no glyph for '%s' in \"%s\"\n", CODES[language], glyph, drawn);
                }
                CHECK(known);
                cursor += length;
            }
        }
        /* Texts that are only numbers. */
        CHECK(app_gfx_text_width(&gfx, ART_FONT_HEAD, "+") > 0 && app_gfx_text_width(&gfx, ART_FONT_HEAD, "-") > 0);
        CHECK(app_gfx_text_width(&gfx, ART_FONT_LABEL, "%") > 0 && app_gfx_text_width(&gfx, ART_FONT_LABEL, ":") > 0);
        CHECK(app_gfx_text_width(&gfx, ART_FONT_SCORE, ":") > 0 && app_gfx_text_width(&gfx, ART_FONT_SCORE, ".") > 0);
        CHECK(app_gfx_text_width(&gfx, ART_FONT_GIANT, "0") > 0);
    }
}

static void translations_take_the_same_numbers(void)
{
    for (int text = 0; text < TEXT_COUNT; ++text) {
        char first[8], other[8];
        places(first, APP_VIEW_TEXTS[text].words[0]);
        for (int language = 1; language < APP_GAME_LANGUAGE_COUNT; ++language) {
            places(other, APP_VIEW_TEXTS[text].words[language]);
            CHECK(!strcmp(first, other));
        }
    }
}

static void every_language_has_its_own_title(void)
{
    const char *const *titles = APP_VIEW_TEXTS[TEXT_TITLE].words;
    for (int i = 0; i < APP_GAME_LANGUAGE_COUNT; ++i) {
        for (int j = i + 1; j < APP_GAME_LANGUAGE_COUNT; ++j) {
            CHECK(strcmp(titles[i], titles[j]) != 0);
        }
    }
}

static void translations_fit_their_places(void)
{
    enum { ANYWHERE = 440, KEY = 84, PILL = 72, SIGN = 58, ITEM = 136, BOX = 324, ABOUT = 210 };
    static const struct {
        int text, width;
    } LIMITS[] = {
        {TEXT_TITLE, 420},
        {TEXT_SETTINGS, KEY}, {TEXT_NEXT, KEY}, {TEXT_CHANGE, KEY}, {TEXT_BACK, KEY}, {TEXT_GO, KEY},
        {TEXT_GIVE_UP, KEY}, {TEXT_START, KEY}, {TEXT_CLIMB, KEY}, {TEXT_TURN, KEY}, {TEXT_HOME, KEY},
        {TEXT_AGAIN, KEY}, {TEXT_QUIT, KEY}, {TEXT_RESUME, KEY},
        {TEXT_GENTLE, PILL}, {TEXT_NORMAL, PILL}, {TEXT_ROUGH, PILL}, {TEXT_OFF, PILL},
        {TEXT_FLOOR, SIGN}, {TEXT_STAGE, SIGN}, {TEXT_LEFT_TO_GO, SIGN}, {TEXT_LEAD, SIGN},
        {TEXT_ITEM_DIFFICULTY, ITEM}, {TEXT_ITEM_VOLUME, ITEM}, {TEXT_ITEM_BRIGHTNESS, ITEM},
        {TEXT_ITEM_LANGUAGE, ITEM}, {TEXT_ITEM_BACK, ITEM}, {TEXT_ITEM_LEAVE, 190}, {TEXT_ITEM_RESUME, 300}, {TEXT_RECORD_KEPT, 180},
        {TEXT_STEPS, ITEM},
        {TEXT_ABOUT_CLASSIC, 280}, {TEXT_ABOUT_LANTERN, 280}, {TEXT_ABOUT_CHALLENGE, ABOUT},
        {TEXT_BIG_WAVE, 132}, {TEXT_STUMBLED, 148}, {TEXT_LIFE_LOST, 208}, {TEXT_LIFE_UP, 228},
        {TEXT_PAUSED, BOX}, {TEXT_PAUSED_HINT, BOX},
        {TEXT_UNPLUGGED, BOX}, {TEXT_UNPLUGGED_HINT, BOX}, {TEXT_TOUCH_HOW, 312}, {TEXT_LANGUAGE, 230},
    };
    for (int language = 0; language < APP_GAME_LANGUAGE_COUNT; ++language) {
        const app_gfx_t gfx = {.width = W, .language = (art_language_t)language};
        for (int text = 0; text < TEXT_COUNT; ++text) {
            int limit = ANYWHERE;
            for (size_t i = 0; i < sizeof(LIMITS) / sizeof(LIMITS[0]); ++i) {
                limit = LIMITS[i].text == text ? LIMITS[i].width : limit;
            }
            char drawn[128];
            fill(drawn, sizeof(drawn), app_view_words(&gfx, text));
            const int width = app_gfx_text_width(&gfx, APP_VIEW_TEXTS[text].font, drawn);
            if (width > limit) {
                printf("%s: \"%s\" is %d wide, there is room for %d\n", CODES[language], drawn, width, limit);
            }
            CHECK(width <= limit);
        }
    }
}

static app_game_handle_t new_game(int language, app_game_mode_t mode)
{
    app_game_handle_t game = NULL;
    const app_game_config_t config = {
        .seed = 5, .tick_hz = APP_GAME_VIEW_TICK_HZ, .best = {41, 133, 54}, .lantern_best = 212,
        .settings = {.difficulty = APP_GAME_NORMAL, .volume = 0, .brightness = 4, .mode = mode,
                     .language = (app_game_language_t)language},
    };
    CHECK(app_game_create(&config, &game) == APP_GAME_OK);
    return game;
}

static void snap(app_game_view_handle_t view, app_game_handle_t game, int language, const char *name)
{
    char file[40];
    snprintf(file, sizeof(file), "%s_%s", CODES[language], name);
    show(view, game, (app_game_view_battery_t) {.known = true, .charging = true, .percent = 64}, file);
}

/* The settings row changes the whole screen at once, through all languages and back. */
static void the_setting_switches_every_text(app_game_view_handle_t view)
{
    static uint16_t seen[APP_GAME_LANGUAGE_COUNT + 1][H][W];
    app_game_handle_t game = new_game(0, APP_GAME_MODE_CLASSIC);
    app_game_press(game, APP_GAME_BUTTON_TURN);
    while (app_game_read(game).item != APP_GAME_ITEM_LANGUAGE) {
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    for (int i = 0; i <= APP_GAME_LANGUAGE_COUNT; ++i) {
        CHECK((int)app_game_read(game).settings.language == i % APP_GAME_LANGUAGE_COUNT);
        snap(view, game, i % APP_GAME_LANGUAGE_COUNT, "settings");
        memcpy(seen[i], s_pixels, sizeof(s_pixels));
        app_game_press(game, APP_GAME_BUTTON_CLIMB);
    }
    for (int i = 0; i < APP_GAME_LANGUAGE_COUNT; ++i) {
        for (int j = i + 1; j < APP_GAME_LANGUAGE_COUNT; ++j) {
            CHECK(memcmp(&seen[i][30], &seen[j][30], 36 * sizeof(seen[i][0])) != 0);      /* the heading */
            CHECK(memcmp(&seen[i][340], &seen[j][340], 40 * sizeof(seen[i][0])) != 0);    /* the last row */
        }
    }
    CHECK(memcmp(&seen[0][30], &seen[APP_GAME_LANGUAGE_COUNT][30], 36 * sizeof(seen[0][0])) == 0);
    app_game_destroy(&game);
}

static void show_every_screen(app_game_view_handle_t view, int language)
{
    app_game_handle_t game = new_game(language, APP_GAME_MODE_CLASSIC);
    snap(view, game, language, "title");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    snap(view, game, language, "modes");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    climb_to(view, game, 7);
    app_game_menu(game);
    for (int i = 0; i < APP_GAME_VIEW_TICK_HZ; ++i) {
        app_game_update(game);  /* the menu ignores buttons for a moment */
    }
    for (int i = 0; i < APP_GAME_SETTINGS_ROWS - 1; ++i) {
        snap(view, game, language, app_game_read(game).item == APP_GAME_ITEM_LEAVE ? "ingame_leave" : "ingame");
        app_game_press(game, APP_GAME_BUTTON_TURN);
    }
    snap(view, game, language, "ingame_back");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    for (int i = 0; i < 4 * APP_GAME_VIEW_TICK_HZ; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    for (int i = 0; i < 90 * APP_GAME_VIEW_TICK_HZ && app_game_read(game).phase == APP_GAME_PLAYING; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    for (int i = 0; i < 80; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    CHECK(app_game_read(game).phase == APP_GAME_OVER);
    snap(view, game, language, "over");
    app_game_destroy(&game);

    game = new_game(language, APP_GAME_MODE_LANTERN);
    app_game_set_module(game, false);
    snap(view, game, language, "title_touch");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    snap(view, game, language, "start_touch");
    climb_to(view, game, 3);
    app_game_set_module(game, true);
    app_game_set_module(game, false);
    app_game_update(game);
    snap(view, game, language, "unplugged");
    app_game_destroy(&game);

    game = new_game(language, APP_GAME_MODE_CHALLENGE);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    snap(view, game, language, "targets");
    app_game_press(game, APP_GAME_BUTTON_CLIMB);
    climb_to(view, game, 12);
    snap(view, game, language, "race");
    climb_to(view, game, 199);
    app_game_press(game, right_button(game));
    for (int i = 0; i < 80; ++i) {
        app_game_update(game);
        app_game_view_update(view, game, app_game_take_events(game));
    }
    CHECK(app_game_read(game).cause == APP_GAME_CAUSE_ARRIVED);
    snap(view, game, language, "result");
    app_game_destroy(&game);
}

int main(int argc, char **argv)
{
    s_directory = argc > 1 ? argv[1] : NULL;
    every_character_has_a_glyph();
    translations_take_the_same_numbers();
    every_language_has_its_own_title();
    translations_fit_their_places();
    app_game_view_handle_t view = NULL;
    CHECK(app_game_view_create(&view));
    if (view) {
        the_setting_switches_every_text(view);
        for (int language = 0; language < APP_GAME_LANGUAGE_COUNT; ++language) {
            show_every_screen(view, language);
        }
    }
    app_game_view_destroy(&view);
    return check_report("languages");
}
