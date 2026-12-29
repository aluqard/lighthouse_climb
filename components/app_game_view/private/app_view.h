// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stddef.h>
/* State and parts shared by the files that draw the game. */
#include "../../app_math/include/app_math.h"
#include "../include/app_game_view.h"
#include "app_gfx.h"
#include "app_tower.h"

enum {
    WIDTH = APP_GAME_VIEW_WIDTH,
    HEIGHT = APP_GAME_VIEW_HEIGHT,
    STEP_DX = 50,           /* pixels per column */
    STEP_DY = 34,           /* pixels per step */
    HOME_Y = 326,           /* row of the step Wick stands on */
    HUD_BOTTOM = 118,       /* steps fade out below the score */
    STEPS_SHOWN_BELOW = 6,
    STEPS_SHOWN_ABOVE = 8,
    STEPS_SHOWN = STEPS_SHOWN_BELOW + STEPS_SHOWN_ABOVE + 1,
    LOOKAHEAD = 6,          /* steps the camera averages over */
    HOP_TICKS = 6,
    OVER_SCENE_TICKS = 36,  /* the stairs stay visible this long after the end */
    OVER_RISE_TICKS = 24,
    PALETTE_STEPS = 100,
    PALETTE_COUNT = 4,
    PALETTE_MENU = PALETTE_COUNT,  /* dim night behind the menus */
    PALETTE_TITLE,
    PALETTE_TOTAL,
    BACKDROP_ROWS_PER_TICK = 24,    /* a new sky sweeps down in 1/3 s */
    STAR_COUNT = 46,
    SPARK_COUNT = 20,
    SPARK_TICKS = 45,
    OVER_SEA_Y = 286,
    TITLE_SEA_Y = 392,
    SETTINGS_SEA_Y = 408,
    ITEM_TOP = 86,          /* first settings row */
    ITEM_PITCH = 62,
    ITEM_HEIGHT = 56,
    BATTERY_LOW = 15,       /* percent; shown in red from here down */
    FLOOR_X = 441,          /* middle of the floor sign */
    FLOOR_FRESH_STEPS = 4,  /* the sign stays lit this long on a new floor */
    FLOOR_BAR_X = 468,
    FLOOR_BAR_BOTTOM = 361,
    FLOOR_BAR_HEIGHT = 128,
    MODE_TOP = 74,          /* first row of the mode menu */
    MODE_PITCH = 92,
    MODE_HEIGHT = 82,
    MENU_BACK_HEIGHT = 48,
    TARGET_TOP = 72,        /* first row of the goal menu */
    TARGET_PITCH = 55,
    TARGET_HEIGHT = 50,
    TEXT_CAPACITY = 64,
    BURST_TICKS = 48,       /* light spreading from a candle */
    NOTICE_TICKS = 90,
    TOUCH_TICKS = 8,        /* a touched side stays lit */
    STUMBLE_TICKS = 14,
    TOWER_SHADES = 12,      /* steps in which the tower darkens */
    SEA_CREST = 14,         /* highest crest above the water level, pixels */
};

_Static_assert((int)ART_LANGUAGE_COUNT == (int)APP_GAME_LANGUAGE_COUNT && (int)ART_JAPANESE == (int)APP_GAME_JAPANESE,
               "the game and the fonts count languages alike");
_Static_assert((int)APP_TOWER_BAND_HEIGHT == 10 * STEP_DY, "a painted band is ten steps high");
_Static_assert((int)APP_TOWER_FLOOR_HEIGHT == (int)APP_GAME_BEACON_STEPS * STEP_DY, "every beacon begins a floor");

#define FLAME 0xFFC247U
#define INK 0x0A0F2BU
#define WHITE 0xFFFFFFU
#define PALE 0xC9D4FFU
#define MINT 0x8FE0B4U
#define ALARM 0xE5484DU
#define ROSE 0xFF8A80U
#define ROW 0x182257U
#define UNLIT 0x34427FU

typedef struct {
    uint32_t sky_top, sky_bottom, ridge, sea, deep, foam;
    int16_t moon_x;  /* beside the tower while climbing; 0 = no moon */
} palette_t;

typedef struct {
    art_font_id_t font;
    const char *words[ART_LANGUAGE_COUNT];
} text_t;

enum {
#define APP_TEXT(name, font, ...) TEXT_##name,
#include "app_texts.h"
#undef APP_TEXT
    TEXT_COUNT,
};

typedef struct {
    float x, y;    /* column, step */
} place_t;

typedef struct {
    float x, y, vx, vy;  /* pixels, pixels per tick */
    uint32_t color;
    uint8_t left;        /* ticks */
} spark_t;

struct app_game_view {
    app_game_snapshot_t state;
    app_game_view_battery_t battery;
    int32_t columns[STEPS_SHOWN];
    uint32_t first_step;
    uint32_t steps;       /* valid entries in columns */
    place_t camera;
    place_t hop_from;
    place_t hop_to;
    float tide;           /* drawn water height, in steps */
    float swell;          /* wave size, 1 = calm */
    float light;          /* drawn light of the lantern, 0..1 */
    int32_t shade;        /* darkness the tower is painted with, 0..TOWER_SHADES */
    uint32_t burst;       /* ticks left of the candle effect */
    uint32_t stun_age;    /* ticks since the last lost life */
    int32_t hint;         /* key to draw for a gentle game by touch: -1 left, +1 right, 0 none */
    uint32_t touched[2];  /* ticks left of the lit left and right side */
    uint32_t notice;      /* ticks left of the healed life notice */
    int32_t palette;      /* shown by the backdrop, being painted downwards */
    int32_t painted_rows;
    uint32_t random;
    spark_t sparks[SPARK_COUNT];
    float ridge[WIDTH];
    float foam_line[WIDTH];
    float sea_line[WIDTH];
    float deep_line[WIDTH];
    app_tower_t tower;
    uint16_t backdrop[WIDTH * HEIGHT];
};

/* ---- helpers ---- */

static inline float unit(float value)
{
    return value < 0 ? 0 : (value > 1 ? 1 : value);
}

static inline float ease(float t)
{
    t = unit(t);
    return t * t * (3 - 2 * t);
}

/* The settings, from the title or over a game. */
static inline bool in_settings(const struct app_game_view *view)
{
    return view->state.phase == APP_GAME_SETTINGS || view->state.settings_open;
}

static inline bool on_the_stairs(const struct app_game_view *view)
{
    return !in_settings(view) && (view->state.phase == APP_GAME_PLAYING || view->state.phase == APP_GAME_OVER);
}

/* The lantern mode while the stairs are visible. */
static inline bool lantern_mode(const struct app_game_view *view)
{
    return view->state.settings.mode == APP_GAME_MODE_LANTERN && on_the_stairs(view);
}

/* The challenge mode while the stairs are visible. */
static inline bool challenge_mode(const struct app_game_view *view)
{
    return view->state.settings.mode == APP_GAME_MODE_CHALLENGE && on_the_stairs(view);
}

/* Wick's lantern, and with it the tower's windows. */
static inline bool lantern_lit(const struct app_game_view *view)
{
    return view->state.phase == APP_GAME_PLAYING || view->state.phase_ticks < OVER_SCENE_TICKS / 2 ||
           view->state.cause == APP_GAME_CAUSE_ARRIVED || view->state.cause == APP_GAME_CAUSE_QUIT;
}

static inline float seconds(const struct app_game_view *view)
{
    /* Wrapped long before float precision would make the waves jitter. */
    return (float)(view->state.tick % (APP_GAME_VIEW_TICK_HZ * 3600U)) / APP_GAME_VIEW_TICK_HZ;
}

static inline float screen_x(const struct app_game_view *view, float column)
{
    return WIDTH / 2 + (column - view->camera.x) * STEP_DX;
}

static inline float screen_y(const struct app_game_view *view, float step)
{
    return HOME_Y - (step - view->camera.y) * STEP_DY;
}

/* True distance while the water is close; a longer lead is squeezed so that the
 * water stays in sight at the bottom edge. */
static inline float sea_level(const struct app_game_view *view)
{
    const float near = 2.5f, squeeze = .18f;
    const float lead = view->camera.y - view->tide;
    return HOME_Y + (lead <= near ? lead : near + (lead - near) * squeeze) * STEP_DY;
}

static inline float column_of(const struct app_game_view *view, uint32_t step)
{
    const uint32_t index = step - view->first_step;
    return index < view->steps ? (float)view->columns[index] : view->hop_to.x;
}

extern const palette_t APP_VIEW_PALETTES[PALETTE_TOTAL];
extern const text_t APP_VIEW_TEXTS[TEXT_COUNT];

/* ---- parts shared by the screens (app_view_parts.c) ---- */

/* A TEXT_* in the language of the surface; some are formats, see app_texts.h. */
const char *app_view_words(const app_gfx_t *gfx, int text);
/* Centred on x. */
void app_view_text(const app_gfx_t *gfx, int text, float x, float y, uint32_t color, uint32_t alpha);
void app_view_text_left(const app_gfx_t *gfx, int text, float x, float y, uint32_t color);
void app_view_sea(struct app_game_view *view, const app_gfx_t *gfx, float level, float swell);
/* The drawn button sits on the same side as the physical one. */
void app_view_key(const app_gfx_t *gfx, bool turn, float y, art_sprite_id_t icon, int text);
/* The two buttons with their in-game icons. */
void app_view_key_hint(const app_gfx_t *gfx, bool turn, float y, int text);
void app_view_battery(const struct app_game_view *view, const app_gfx_t *gfx, float right, float y);
void app_view_lantern_light(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y, float radius,
                            float strength);
/* Card of a menu row, framed when selected. */
void app_view_row(const app_gfx_t *gfx, float top, float height, bool selected);
/* Message in place of the best score while climbing. */
void app_view_notice(const app_gfx_t *gfx, int text, float width, uint32_t box, uint32_t color, uint32_t alpha);

/* ---- the lantern mode (app_view_lantern.c); (x, y) is the lantern ---- */

/* 0..1: how well a place is lit by the lantern. */
float app_view_seen(const struct app_game_view *view, float distance);
/* True while the light of a candle sweeps over this distance. */
bool app_view_flashes(const struct app_game_view *view, float distance);
void app_view_burst_glow(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y);
void app_view_burst_sparks(const struct app_game_view *view, const app_gfx_t *gfx, float x, float y);
void app_view_lives(const struct app_game_view *view, const app_gfx_t *gfx);

/* ---- the challenge mode (app_view_race.c) ---- */

/* Minutes, seconds and tenths. */
void app_view_time(char *text, size_t size, uint32_t ticks);
/* The best run of a goal in a few characters; false when there is none. */
bool app_view_record(const app_gfx_t *gfx, char *text, size_t size, const app_game_snapshot_t *state, uint8_t target);
/* Sign with the lead over the ghost, and a bar with both runners. */
void app_view_race_sign(const struct app_game_view *view, const app_gfx_t *gfx);
void app_view_ghost(const struct app_game_view *view, const app_gfx_t *gfx);
void app_view_race_hud(const struct app_game_view *view, const app_gfx_t *gfx);
void app_view_result(struct app_game_view *view, const app_gfx_t *gfx);

/* ---- the climb (app_view_play.c) ---- */

/* 0..OPAQUE: things fade out before they run into the score. */
uint32_t app_view_below_score(float top);

void app_view_world(struct app_game_view *view, const app_gfx_t *gfx);
void app_view_hud(const struct app_game_view *view, const app_gfx_t *gfx);
void app_view_playing(struct app_game_view *view, const app_gfx_t *gfx);

/* ---- playing by touch (app_view_touch.c) ---- */

/* Tints both places to touch; `marked` adds the icons of the buttons. */
void app_view_touch_pads(const struct app_game_view *view, const app_gfx_t *gfx, bool marked);

/* ---- the other screens (app_view_screens.c) ---- */

void app_view_targets(struct app_game_view *view, const app_gfx_t *gfx);
void app_view_modes(struct app_game_view *view, const app_gfx_t *gfx);
void app_view_title(struct app_game_view *view, const app_gfx_t *gfx);
void app_view_settings(struct app_game_view *view, const app_gfx_t *gfx);
void app_view_over(struct app_game_view *view, const app_gfx_t *gfx);
