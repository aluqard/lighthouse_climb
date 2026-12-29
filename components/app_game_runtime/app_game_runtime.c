// SPDX-License-Identifier: Apache-2.0
#include "include/app_game_runtime.h"
#include <stdio.h>
#include <stdlib.h>
/* Engine Host accepts source lists, not component include paths. Reference only
 * public headers so these translation units work on both targets. */
#include "../app_battery/include/app_battery.h"
#include "../app_buttons/include/app_buttons.h"
#include "../app_feedback/include/app_feedback.h"
#include "../app_game/include/app_game.h"
#include "../app_game_view/include/app_game_view.h"
#include "../app_screen/include/app_screen.h"
#include "../app_store/include/app_store.h"
#include "private/game_config.h"
#include "raylib_lite_raylib.h"

typedef struct {
    app_game_handle_t game;
    app_game_view_handle_t view;
    uint8_t brightness;  /* level the panel shows */
    uint32_t fingers;    /* one bit per track id touching the screen */
} runtime_state_t;

static void shutdown(void *value)
{
    runtime_state_t *state = value;
    app_buttons_stop();
    app_feedback_stop();
    app_game_view_destroy(&state->view);
    app_game_destroy(&state->game);
}

static void apply_settings(runtime_state_t *state, const app_game_settings_t *settings)
{
    app_feedback_set_volume((float)settings->volume / APP_GAME_LEVELS);
    if (settings->brightness != state->brightness) {
        state->brightness = settings->brightness;
        (void)app_screen_set_brightness((uint8_t)(settings->brightness * 100 / APP_GAME_LEVELS));
    }
}

_Static_assert((int)APP_STORE_DIFFICULTIES == (int)APP_GAME_DIFFICULTY_COUNT, "one stored best per difficulty");

static app_game_config_t load(void)
{
    app_store_data_t stored;
    app_store_load(&stored);
    app_game_config_t config = {
        .seed = app_store_seed(), .tick_hz = GAME_TICK_HZ, .lantern_best = stored.lantern_best,
        /* The game replaces values out of range; keep them so while narrowing. */
        .settings = {
            .difficulty = (app_game_difficulty_t)stored.difficulty,
            .volume = (uint8_t)(stored.volume > UINT8_MAX ? UINT8_MAX : stored.volume),
            .brightness = (uint8_t)(stored.brightness > UINT8_MAX ? UINT8_MAX : stored.brightness),
            .mode = (app_game_mode_t)stored.mode,
            .target = (uint8_t)(stored.target > UINT8_MAX ? UINT8_MAX : stored.target),
            .language = (app_game_language_t)stored.language,
        },
    };
    for (int i = 0; i < APP_GAME_DIFFICULTY_COUNT; ++i) {
        config.best[i] = stored.best[i];
    }
    return config;
}

/* Without them the challenges simply have no ghosts. */
static void load_runs(app_game_handle_t game)
{
    enum { LONGEST = APP_GAME_TARGET_COUNT * APP_GAME_TARGET_STEPS };
    uint16_t *step_ticks = malloc(LONGEST * sizeof(*step_ticks));
    for (uint8_t target = 0; step_ticks && target < APP_GAME_TARGET_COUNT; ++target) {
        const uint32_t steps = app_store_load_run(target, step_ticks, LONGEST);
        if (steps) {
            (void)app_game_load_run(game, target, step_ticks, steps);
        }
    }
    free(step_ticks);
}

static int initialize(void *value, const char *asset_root)
{
    (void)asset_root;
    runtime_state_t *state = value;
    const app_game_config_t config = load();
    /* A panel that refuses to turn still shows a playable, sideways game. */
    (void)app_screen_turn_right_edge_down();
    /* Before touch polling starts, see app_battery. No gauge, no battery sign. */
    (void)app_battery_start();
    if (app_game_create(&config, &state->game) != APP_GAME_OK || !app_game_view_create(&state->view) ||
            !app_buttons_start()) {
        shutdown(state);
        return -1;
    }
    load_runs(state->game);
    const app_game_settings_t settings = app_game_read(state->game).settings;
    app_feedback_start((float)settings.volume / APP_GAME_LEVELS);
    apply_settings(state, &settings);
    InitWindow(GAME_WIDTH, GAME_HEIGHT, GAME_NAME);
    SetTargetFPS(GAME_TICK_HZ);
    return 0;
}

static void touch(runtime_state_t *state, int32_t x, int32_t y)
{
    if (app_game_read(state->game).module_present) {
        app_game_toggle_pause(state->game);  /* the buttons do the rest */
        return;
    }
    app_screen_turn_point(&x, &y);
    const app_game_view_touch_t found = app_game_view_touch(state->view, x, y);
    switch (found.kind) {
    case APP_GAME_VIEW_TOUCH_TURN:
        app_game_press(state->game, APP_GAME_BUTTON_TURN);
        break;
    case APP_GAME_VIEW_TOUCH_CLIMB:
        app_game_press(state->game, APP_GAME_BUTTON_CLIMB);
        break;
    case APP_GAME_VIEW_TOUCH_ROW:
        app_game_pick(state->game, found.row);
        break;
    case APP_GAME_VIEW_TOUCH_RESUME:
        app_game_toggle_pause(state->game);
        break;
    default:
        break;
    }
}

static void input(void *value, const raylib_lite_game_input_v1_t *event)
{
    runtime_state_t *state = value;
    if (!event) {
        return;
    }
    if (event->type == RAYLIB_LITE_GAME_INPUT_POINTER && event->track_id >= 0 && event->track_id < 32) {
        /* Fingers that move or stay repeat their event; only a new one counts. */
        const uint32_t finger = 1U << event->track_id;
        if (event->pressed && !(state->fingers & finger)) {
            touch(state, (int32_t)event->x, (int32_t)event->y);
        }
        state->fingers = event->pressed ? state->fingers | finger : state->fingers & ~finger;
    } else if (event->type == RAYLIB_LITE_GAME_INPUT_ACTION) {
        app_buttons_host_action(event->code, event->pressed);
    } else if (event->type == RAYLIB_LITE_GAME_INPUT_CONTROL) {
        const bool paused = app_game_read(state->game).paused;
        if ((event->code == RAYLIB_LITE_GAME_CONTROL_PAUSE && !paused) ||
                (event->code == RAYLIB_LITE_GAME_CONTROL_RESUME && paused)) {
            app_game_toggle_pause(state->game);
        }
    }
}

static void save(const app_game_snapshot_t *game)
{
    app_store_data_t data = {
        .difficulty = (uint32_t)game->settings.difficulty, .volume = game->settings.volume,
        .brightness = game->settings.brightness, .lantern_best = game->lantern_best,
        .mode = (uint32_t)game->settings.mode, .target = game->settings.target,
        .language = (uint32_t)game->settings.language,
    };
    for (int i = 0; i < APP_GAME_DIFFICULTY_COUNT; ++i) {
        data.best[i] = game->bests[i];
    }
    (void)app_store_save(&data);
}

static void save_run(app_game_handle_t game, uint8_t target)
{
    uint32_t steps;
    const uint16_t *step_ticks = app_game_best_run(game, target, &steps);
    if (step_ticks) {
        (void)app_store_save_run(target, step_ticks, steps);
    }
}

static app_feedback_cue_t over_cue(app_game_cause_t cause)
{
    return cause == APP_GAME_CAUSE_ARRIVED ? APP_FEEDBACK_BEACON
           : cause == APP_GAME_CAUSE_QUIT ? APP_FEEDBACK_TURN : APP_FEEDBACK_OVER;
}

static void react(runtime_state_t *state, const app_game_snapshot_t *game, uint32_t events)
{
    /* One cue per tick, the most important one first. */
    const struct {
        uint32_t event;
        app_feedback_cue_t cue;
    } CUES[] = {
        {APP_GAME_EVENT_NEW_BEST, APP_FEEDBACK_NEW_BEST}, {APP_GAME_EVENT_OVER, over_cue(game->cause)},
        {APP_GAME_EVENT_STUMBLED, APP_FEEDBACK_LIFE_LOST}, {APP_GAME_EVENT_CANDLE, APP_FEEDBACK_CANDLE},
        {APP_GAME_EVENT_LIFE_UP, APP_FEEDBACK_LIFE_UP},
        {APP_GAME_EVENT_BEACON, APP_FEEDBACK_BEACON}, {APP_GAME_EVENT_WAVE, APP_FEEDBACK_WAVE},
        {APP_GAME_EVENT_START, APP_FEEDBACK_START}, {APP_GAME_EVENT_TURN, APP_FEEDBACK_TURN},
        {APP_GAME_EVENT_CLIMB, APP_FEEDBACK_CLIMB}, {APP_GAME_EVENT_SETTING, APP_FEEDBACK_START},
        {APP_GAME_EVENT_MENU, APP_FEEDBACK_TURN},
    };
    if (events & APP_GAME_EVENT_SETTING) {
        /* First, so that the cue below is heard at the new volume. */
        apply_settings(state, &game->settings);
    }
    for (size_t i = 0; i < sizeof(CUES) / sizeof(CUES[0]); ++i) {
        if (events & CUES[i].event) {
            app_feedback_play(CUES[i].cue);
            break;
        }
    }
    const bool challenge = game->settings.mode == APP_GAME_MODE_CHALLENGE;
    if (challenge && (events & APP_GAME_EVENT_NEW_BEST)) {
        save_run(state->game, game->settings.target);
    }
    if ((events & APP_GAME_EVENT_SETTING) || (!challenge && (events & APP_GAME_EVENT_NEW_BEST))) {
        save(game);
    }
}

static void show_hint(app_game_handle_t game)
{
    app_game_button_t button;
    if (app_game_hint(game, &button)) {
        app_buttons_show_hint(button == APP_GAME_BUTTON_TURN ? APP_BUTTON_LEFT : APP_BUTTON_RIGHT);
    } else {
        app_buttons_clear_hint();
    }
}

static void update(void *value)
{
    runtime_state_t *state = value;
    app_game_set_module(state->game, app_buttons_status() != APP_BUTTONS_MISSING);
    app_button_t button;
    while (app_buttons_take(&button)) {
        if (button == APP_BUTTON_HOME) {
            app_game_menu(state->game);
        } else {
            app_game_press(state->game, button == APP_BUTTON_LEFT ? APP_GAME_BUTTON_TURN : APP_GAME_BUTTON_CLIMB);
        }
    }
    app_game_update(state->game);
    show_hint(state->game);
    const uint32_t events = app_game_take_events(state->game);
    const app_game_snapshot_t game = app_game_read(state->game);
    app_game_view_update(state->view, state->game, events);
    const app_battery_t battery = app_battery_read();
    app_game_view_set_battery(state->view, (app_game_view_battery_t) {
        battery.known, battery.charging, battery.percent
    });
    react(state, &game, events);
}

static int render(void *value)
{
    runtime_state_t *state = value;
    BeginDrawing();
    if (!raylib_lite_raylib_frame_available()) {
        EndDrawing();
        return -1;
    }
    int width = 0, height = 0;
    size_t stride = 0;
    uint16_t *pixels = raylib_lite_raylib_get_framebuffer(&width, &height, &stride);
    const bool fits = pixels && width == GAME_WIDTH && height == GAME_HEIGHT;
    if (fits) {
        app_game_view_draw(state->view, pixels, (int32_t)stride);
    }
    EndDrawing();
    return fits ? 0 : -1;
}

static uint32_t state_hash(const void *value)
{
    const app_game_snapshot_t game = app_game_read(((const runtime_state_t *)value)->game);
    /* Hash named fields, avoiding platform-dependent struct padding. */
    const uint32_t fields[] = {
        (uint32_t)game.phase, (uint32_t)game.cause, (uint32_t)game.wave, game.score, game.best,
        (uint32_t)game.facing, (uint32_t)(game.gap * 1000.0f), game.tick, game.countdown_ticks,
        game.paused, game.module_present, (uint32_t)game.settings.difficulty,
        game.settings.volume, game.settings.brightness, (uint32_t)game.item,
        (uint32_t)game.settings.mode, game.row, game.lives, game.stage, (uint32_t)(game.light * 1000.0f),
        game.settings_open, game.candle, game.stun_ticks, game.settings.target, game.race_ticks, game.ghost_step,
        (uint32_t)game.settings.language,
    };
    uint32_t hash = 17;
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        hash = hash * 31U + fields[i];
    }
    return hash;
}

static int state_json(const void *value, char *output, size_t capacity)
{
    static const char *const PHASES[] = {"title", "playing", "over", "settings", "modes", "targets"};
    static const char *const CAUSES[] = {"none", "fell", "tide", "dark", "arrived", "quit"};
    static const char *const WAVES[] = {"calm", "warning", "surge", "ebb"};
    static const char *const DIFFICULTIES[] = {"gentle", "normal", "rough"};
    static const char *const ITEMS[] = {"difficulty", "volume", "brightness", "language", "leave", "back"};
    static const char *const LANGUAGES[] = {"ko", "en", "zh", "ja"};
    static const char *const MODES[] = {"classic", "lantern", "challenge"};
    if (!output || !capacity) {
        return -1;
    }
    const app_game_handle_t handle = ((const runtime_state_t *)value)->game;
    const app_game_snapshot_t game = app_game_read(handle);
    int32_t here = 0, next = 0;
    const bool known = app_game_step_column(handle, game.score, &here) &&
                       app_game_step_column(handle, game.score + 1, &next);
    app_game_button_t hint;
    const bool hinted = app_game_hint(handle, &hint);
    const int size = snprintf(output, capacity,
                              "{\"phase\":\"%s\",\"cause\":\"%s\",\"wave\":\"%s\",\"score\":%lu,\"best\":%lu,"
                              "\"facing\":%ld,\"next\":%ld,\"gap_milli\":%ld,\"tick\":%lu,\"countdown\":%lu,"
                              "\"paused\":%s,\"settings_open\":%s,\"module\":%s,\"unplugged\":%s,\"difficulty\":\"%s\",\"volume\":%u,"
                              "\"brightness\":%u,\"language\":\"%s\",\"item\":\"%s\",\"hint\":\"%s\","
                              "\"mode\":\"%s\",\"row\":%u,\"lives\":%u,\"stage\":%u,\"light_milli\":%ld,"
                              "\"candle\":%lu,\"stun\":%lu,\"goal\":%lu,\"race\":%lu,\"ghost\":%lu,"
                              "\"rival_steps\":%lu,\"rival_ticks\":%lu,\"state_hash\":\"%08lx\"}",
                              PHASES[game.phase], CAUSES[game.cause], WAVES[game.wave],
                              (unsigned long)game.score, (unsigned long)game.best, (long)game.facing,
                              (long)(known ? next - here : 0), (long)(game.gap * 1000.0f),
                              (unsigned long)game.tick, (unsigned long)game.countdown_ticks,
                              game.paused ? "true" : "false", game.settings_open ? "true" : "false",
                              game.module_present ? "true" : "false", game.unplugged ? "true" : "false",
                              DIFFICULTIES[game.settings.difficulty], game.settings.volume,
                              game.settings.brightness, LANGUAGES[game.settings.language], ITEMS[game.item],
                              !hinted ? "none" : hint == APP_GAME_BUTTON_TURN ? "turn" : "climb",
                              MODES[game.settings.mode], game.row, game.lives, game.stage,
                              (long)(game.light * 1000.0f), (unsigned long)game.candle, (unsigned long)game.stun_ticks,
                              (unsigned long)game.goal, (unsigned long)game.race_ticks, (unsigned long)game.ghost_step,
                              (unsigned long)game.rival.steps, (unsigned long)game.rival.ticks,
                              (unsigned long)state_hash(value));
    return size < 0 || (size_t)size >= capacity ? -1 : size;
}

static const raylib_lite_game_module_v1_t s_module = {
    .descriptor = {
        RAYLIB_LITE_GAME_MODULE_ABI_V1, GAME_NAME, "Lighthouse Climb",
        GAME_WIDTH, GAME_HEIGHT, GAME_TICK_HZ, 1
    },
    .state_size = sizeof(runtime_state_t),
    .initialize = initialize, .shutdown = shutdown, .input = input,
    .update = update, .render = render,
    .state_hash = state_hash, .state_json = state_json,
};

const raylib_lite_game_module_v1_t *app_game_runtime_module(void)
{
    return &s_module;
}
