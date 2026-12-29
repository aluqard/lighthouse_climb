// SPDX-License-Identifier: Apache-2.0
#include "include/app_game_view.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "private/app_view.h"

const palette_t APP_VIEW_PALETTES[PALETTE_TOTAL] = {
    {0x0B1238, 0x2C3F86, 0x1B2A66, 0x0E6E7C, 0x0A5162, 0xBFF3E6, 38},  /* harbour night */
    {0x08262B, 0x3D7A6A, 0x174840, 0x3B6F45, 0x24502F, 0xE6F5C4, 38},  /* kelp mist */
    {0x10082E, 0x1F5C66, 0x1D2F5C, 0x2B57A8, 0x1C3A7D, 0xD6E2FF, 0},   /* aurora */
    {0x2B2350, 0xE07F68, 0x5B3A6B, 0x5A4FA3, 0x3E3780, 0xFFE3D0, 0},   /* dawn */
    {0x0A0F31, 0x202D65, 0x152052, 0x0E6E7C, 0x0A5162, 0xBFF3E6, 0},   /* menus */
    {0x0B1238, 0x2C3F86, 0x1B2A66, 0x0E6E7C, 0x0A5162, 0xBFF3E6, 418}, /* title */
};

/* ---- backdrop ---- */

static void build_ridge(struct app_game_view *view)
{
    static const struct {
        float x, width, height;
    } STACKS[] = {{-20, 120, 150}, {92, 60, 92}, {330, 84, 120}, {404, 110, 188}};
    static const float SHAPE[][2] = {{0, 0}, {.16f, 1.15f}, {.42f, 1.42f}, {.72f, 1.2f}, {1, 0}};
    for (int x = 0; x < WIDTH; ++x) {
        view->ridge[x] = HEIGHT;
        for (size_t i = 0; i < sizeof(STACKS) / sizeof(STACKS[0]); ++i) {
            const float at = ((float)x + .5f - STACKS[i].x) / STACKS[i].width;
            for (size_t p = 0; p + 1 < sizeof(SHAPE) / sizeof(SHAPE[0]); ++p) {
                if (at >= SHAPE[p][0] && at < SHAPE[p + 1][0]) {
                    const float t = (at - SHAPE[p][0]) / (SHAPE[p + 1][0] - SHAPE[p][0]);
                    const float height = SHAPE[p][1] + (SHAPE[p + 1][1] - SHAPE[p][1]) * t;
                    view->ridge[x] = fminf(view->ridge[x], HEIGHT - height * STACKS[i].height);
                }
            }
        }
    }
}

static void paint_backdrop(struct app_game_view *view, int32_t rows)
{
    const palette_t *palette = &APP_VIEW_PALETTES[view->palette];
    app_gfx_t gfx = {view->backdrop, WIDTH, WIDTH, view->painted_rows, view->painted_rows + rows, ART_KOREAN};
    if (gfx.clip_bottom > HEIGHT) {
        gfx.clip_bottom = HEIGHT;
    }
    if (gfx.clip_top >= gfx.clip_bottom) {
        return;
    }
    app_gfx_gradient(&gfx, 0, HEIGHT, palette->sky_top, palette->sky_bottom);
    uint32_t star = 77;
    for (int i = 0; i < STAR_COUNT; ++i) {
        float values[3];
        for (int v = 0; v < 3; ++v) {
            star = star * 1664525U + 1013904223U;
            values[v] = (float)(star >> 16) / 65536.0f;
        }
        app_gfx_circle(&gfx, values[0] * WIDTH, values[1] * 300, .8f + values[2] * .9f,
                       app_gfx_mix(palette->sky_bottom, WHITE, .65f), APP_GFX_OPAQUE);
    }
    if (palette->moon_x) {
        app_gfx_sprite(&gfx, ART_MOON, palette->moon_x, 196, false, 27);
    }
    app_gfx_terrain(&gfx, view->ridge, HEIGHT, palette->ridge);
    view->painted_rows = gfx.clip_bottom;
}

/* The tower gets darker with the lantern. */
static void paint_tower(struct app_game_view *view)
{
    const palette_t *palette = &APP_VIEW_PALETTES[view->palette];
    const float dark = .72f * (float)view->shade / TOWER_SHADES;
    app_tower_paint(&view->tower, app_gfx_mix(palette->sky_top, 0x050817, dark),
                    app_gfx_mix(palette->sky_bottom, 0x050817, dark));
}

/* Start a new sky; paint_backdrop then replaces the old one from the top. */
static void set_palette(struct app_game_view *view, int32_t palette)
{
    view->palette = palette;
    view->painted_rows = 0;
    paint_tower(view);
}

/* ---- animation ---- */

static uint32_t next_random(struct app_game_view *view)
{
    view->random = view->random * 1664525U + 1013904223U;
    return view->random >> 8;
}

static void add_sparks(struct app_game_view *view, float x, float y, uint32_t color)
{
    for (int i = 0; i < SPARK_COUNT; ++i) {
        const float spread = (float)(next_random(view) % 1000) / 500.0f - 1;
        const float lift = (float)(next_random(view) % 1000) / 1000.0f;
        view->sparks[i] = (spark_t) {
            x, y, spread * 3.2f, -2.0f - lift * 3.5f, color,
            (uint8_t)(SPARK_TICKS / 2 + next_random(view) % (SPARK_TICKS / 2))
        };
    }
}

static void update_sparks(struct app_game_view *view)
{
    for (int i = 0; i < SPARK_COUNT; ++i) {
        spark_t *spark = &view->sparks[i];
        if (spark->left) {
            --spark->left;
            spark->x += spark->vx;
            spark->y += spark->vy;
            spark->vy += .16f;
        }
    }
}

static void read_steps(struct app_game_view *view, app_game_handle_t game)
{
    const uint32_t score = view->state.score;
    view->first_step = score > STEPS_SHOWN_BELOW ? score - STEPS_SHOWN_BELOW : 0;
    view->steps = 0;
    while (view->steps < STEPS_SHOWN && view->first_step + view->steps <= score + STEPS_SHOWN_ABOVE &&
            app_game_step_column(game, view->first_step + view->steps, &view->columns[view->steps])) {
        ++view->steps;
    }
}

static place_t camera_target(const struct app_game_view *view)
{
    float sum = 0;
    for (uint32_t i = 0; i <= LOOKAHEAD; ++i) {
        sum += column_of(view, view->state.score + i);
    }
    return (place_t) {
        sum / (LOOKAHEAD + 1), (float)view->state.score
    };
}

static void follow_state(struct app_game_view *view, app_game_handle_t game, uint32_t events)
{
    const app_game_snapshot_t *state = &view->state;
    read_steps(view, game);
    if (events & APP_GAME_EVENT_START) {
        view->hop_from = view->hop_to = (place_t) {
            column_of(view, 0), 0
        };
        view->camera = camera_target(view);
        view->tide = -state->gap;
        view->swell = 1;
    }
    if (events & APP_GAME_EVENT_CLIMB) {
        /* The model already moved on, so hop from where Wick was drawn last. */
        const float column = column_of(view, state->score);
        const float previous = column_of(view, state->score - 1);
        view->hop_from = (place_t) {
            previous, (float)state->score - 1
        };
        view->hop_to = (place_t) {
            column, (float)state->score
        };
    }
    if ((events & APP_GAME_EVENT_OVER) && state->cause == APP_GAME_CAUSE_FELL) {
        const float column = column_of(view, state->score);
        view->hop_from = (place_t) {
            column, (float)state->score
        };
        view->hop_to = (place_t) {
            column + (float)state->facing, (float)state->score + 1
        };
    }
    if (events & APP_GAME_EVENT_BEACON) {
        add_sparks(view, screen_x(view, view->hop_to.x), screen_y(view, view->hop_to.y) - 56, FLAME);
    }
}

static uint32_t count_down(uint32_t ticks)
{
    return ticks ? ticks - 1 : 0;
}

static void follow_lantern(struct app_game_view *view, uint32_t events)
{
    const app_game_snapshot_t *state = &view->state;
    if (events & (APP_GAME_EVENT_START | APP_GAME_EVENT_OVER)) {
        view->burst = view->notice = 0;
    }
    if (events & APP_GAME_EVENT_START) {
        view->light = state->light;
    }
    ++view->stun_age;
    if (events & APP_GAME_EVENT_STUMBLED) {
        view->stun_age = 0;
    }
    if (events & APP_GAME_EVENT_LIFE_UP) {
        view->notice = NOTICE_TICKS;
        add_sparks(view, screen_x(view, view->hop_to.x), screen_y(view, view->hop_to.y) - 40, 0xFF6B6B);
    }
    if (events & APP_GAME_EVENT_CANDLE) {
        view->burst = BURST_TICKS;
    }
    view->light += (state->light - view->light) * .15f;
    const int32_t shade = lantern_mode(view) ? (int32_t)((1 - unit(view->light)) * TOWER_SHADES + .5f) : 0;
    if (shade != view->shade) {
        view->shade = shade;
        paint_tower(view);
    }
}

void app_game_view_update(app_game_view_handle_t view, app_game_handle_t game, uint32_t events)
{
    if (!view) {
        return;
    }
    view->state = app_game_read(game);
    const app_game_snapshot_t *state = &view->state;
    const bool in_game = on_the_stairs(view);
    if (in_game) {
        follow_state(view, game, events);
        const place_t target = camera_target(view);
        view->camera.x += (target.x - view->camera.x) * .16f;
        view->camera.y += (target.y - view->camera.y) * .22f;
        float tide = (float)state->score - state->gap;
        if (state->phase == APP_GAME_OVER && state->cause == APP_GAME_CAUSE_TIDE) {
            tide += 1.6f * unit((float)state->phase_ticks / OVER_SCENE_TICKS);
        }
        view->tide += (tide - view->tide) * .25f;
        const bool rough = state->wave == APP_GAME_WAVE_WARNING || state->wave == APP_GAME_WAVE_SURGE;
        view->swell += ((rough ? 2.1f : 1.0f) - view->swell) * .04f;
    }
    update_sparks(view);
    view->burst = count_down(view->burst);
    view->notice = count_down(view->notice);
    for (int i = 0; i < 2; ++i) {
        view->touched[i] = count_down(view->touched[i]);
    }
    follow_lantern(view, events);
    app_game_button_t next;
    view->hint = state->module_present || !app_game_hint(game, &next) ? 0 : next == APP_GAME_BUTTON_TURN ? -1 : 1;

    int32_t palette = PALETTE_TITLE;
    if (in_settings(view) || state->phase == APP_GAME_MODES || state->phase == APP_GAME_TARGETS) {
        palette = PALETTE_MENU;
    } else if (in_game) {
        palette = (int32_t)(state->score / PALETTE_STEPS % PALETTE_COUNT);
    }
    if (palette != view->palette) {
        const bool cut = palette == PALETTE_MENU || view->palette == PALETTE_MENU;
        set_palette(view, palette);
        if (cut) {
            paint_backdrop(view, HEIGHT);
        }
    }
    paint_backdrop(view, BACKDROP_ROWS_PER_TICK);
}

void app_game_view_set_battery(app_game_view_handle_t view, app_game_view_battery_t battery)
{
    if (view) {
        view->battery = battery;
    }
}

/* ---- drawing ---- */

/* The sky, and the tower while climbing. What the tower hides is not copied. */
static void draw_background(const struct app_game_view *view, const app_gfx_t *gfx)
{
    const bool tower = on_the_stairs(view);
    const int32_t right = APP_TOWER_LEFT + APP_TOWER_WIDTH, left_width = tower ? APP_TOWER_LEFT : WIDTH;
    for (int32_t row = 0; row < HEIGHT; ++row) {
        uint16_t *line = gfx->pixels + row * gfx->stride;
        const uint16_t *sky = view->backdrop + row * WIDTH;
        memcpy(line, sky, (size_t)left_width * sizeof(*line));
        if (tower) {
            memcpy(line + right, sky + right, (size_t)(WIDTH - right) * sizeof(*line));
        }
    }
    if (tower) {
        app_tower_draw(&view->tower, gfx, screen_y(view, 0), view->camera.x * STEP_DX, lantern_lit(view));
    }
}

void app_game_view_draw(app_game_view_handle_t view, uint16_t *pixels, int32_t stride)
{
    if (!view || !pixels) {
        return;
    }
    const app_gfx_t gfx = {pixels, stride, WIDTH, 0, HEIGHT, (art_language_t)view->state.settings.language};
    draw_background(view, &gfx);
    if (in_settings(view)) {
        app_view_settings(view, &gfx);
        return;
    }
    switch (view->state.phase) {
    case APP_GAME_PLAYING:
        app_view_playing(view, &gfx);
        break;
    case APP_GAME_OVER:
        app_view_over(view, &gfx);
        break;
    case APP_GAME_MODES:
        app_view_modes(view, &gfx);
        break;
    case APP_GAME_TARGETS:
        app_view_targets(view, &gfx);
        break;
    default:
        app_view_title(view, &gfx);
        break;
    }
}

bool app_game_view_create(app_game_view_handle_t *out_handle)
{
    if (!out_handle) {
        return false;
    }
    struct app_game_view *view = calloc(1, sizeof(*view));
    *out_handle = view;
    if (!view) {
        return false;
    }
    view->random = 1;
    view->swell = 1;
    view->state.module_present = true;
    build_ridge(view);
    set_palette(view, PALETTE_TITLE);
    paint_backdrop(view, HEIGHT);
    return true;
}

void app_game_view_destroy(app_game_view_handle_t *handle)
{
    if (handle) {
        free(*handle);
        *handle = NULL;
    }
}
