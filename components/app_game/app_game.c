// SPDX-License-Identifier: Apache-2.0
#include "include/app_game.h"
#include <math.h>
#include <stdlib.h>
#include "private/app_lantern.h"
#include "private/app_race.h"
#include "private/app_stairs.h"

enum {
    STEP_RING = 64,  /* power of two, larger than the readable window */
    WAVE_MIN_STEPS = 60,
    WAVE_MAX_STEPS = 90,
    COURSE_SEED = 7001,  /* stairs of the first goal; changing them spoils stored ghosts */
};

static const float START_GAP = 6.0f;           /* steps */
static const float BEACON_PUSH = 4.0f;         /* steps */
static const float TIDE_RAMP_STEPS = 260.0f;
static const float RESTART_GUARD_S = 0.6f;     /* also before settings opened over a game take buttons */
static const float COUNTDOWN_S = 3.0f;
static const float LIFE_STUN_S = 1.0f;
static const float CHALLENGE_STUN_S = 2.0f;
static const float LIFE_GAP = 3.0f;            /* steps; least lead after a lost life */
static const float RELIT = 0.5f;               /* light after the lantern went out */

/* Water speed at the start and the most it gains with height, steps per second,
 * and the speed factor of a big wave. */
static const struct {
    float base;
    float gain;
    float surge;
} DIFFICULTIES[APP_GAME_DIFFICULTY_COUNT] = {
    [APP_GAME_GENTLE] = {1.1f, 3.1f, 1.2f},
    [APP_GAME_NORMAL] = {1.5f, 4.0f, 1.35f},
    [APP_GAME_ROUGH] = {2.0f, 5.1f, 1.5f},
};

static const float EBB_FACTOR = 0.7f;
static const float WAVE_SECONDS[] = {
    [APP_GAME_WAVE_CALM] = 0.0f,
    [APP_GAME_WAVE_WARNING] = 1.2f,
    [APP_GAME_WAVE_SURGE] = 3.0f,
    [APP_GAME_WAVE_EBB] = 4.0f,
};

struct app_game {
    app_game_snapshot_t state;
    app_stairs_t stairs;
    int32_t columns[STEP_RING];
    uint32_t built;       /* highest step in the ring */
    uint32_t next_wave;   /* score that announces the next big wave */
    uint32_t wave_ticks;  /* updates left in the current wave stage */
    uint32_t random;
    uint32_t events;
    uint32_t opened_at;   /* tick at which the settings opened over a game */
    uint16_t tick_hz;
    app_race_t race;
};

static uint32_t to_ticks(const struct app_game *game, float seconds)
{
    return (uint32_t)(seconds * game->tick_hz + 0.5f);
}

static bool frozen(const app_game_snapshot_t *state)
{
    return state->paused || state->countdown_ticks > 0;
}

static void enter(struct app_game *game, app_game_phase_t phase)
{
    game->state.phase = phase;
    game->state.phase_ticks = 0;
    game->state.unplugged = false;
}

static void build_steps(struct app_game *game)
{
    while (game->built < game->state.score + APP_GAME_STEPS_AHEAD) {
        const int32_t column = game->columns[game->built % STEP_RING];
        const int32_t direction = app_stairs_next(&game->stairs, game->built);
        ++game->built;
        game->columns[game->built % STEP_RING] = column + direction;
    }
}

static void plan_wave(struct app_game *game)
{
    game->next_wave = game->state.score + WAVE_MIN_STEPS +
                      app_stairs_random(&game->random) % (WAVE_MAX_STEPS - WAVE_MIN_STEPS + 1);
}

static void place_candle(struct app_game *game)
{
    game->state.candle = app_lantern_next_candle(game->state.score, app_stairs_random(&game->random));
}

static void start(struct app_game *game)
{
    app_game_snapshot_t *state = &game->state;
    enter(game, APP_GAME_PLAYING);
    state->cause = APP_GAME_CAUSE_NONE;
    state->wave = APP_GAME_WAVE_CALM;
    state->score = 0;
    state->facing = 1;
    state->gap = START_GAP;
    state->step_ticks = 0;
    state->tide_running = false;
    state->new_best = false;
    state->stun_ticks = 0;
    state->slip = 0;
    game->wave_ticks = 0;
    game->built = 0;
    game->columns[0] = 0;
    const app_game_mode_t mode = state->settings.mode;
    app_stairs_init(&game->stairs, mode == APP_GAME_MODE_CHALLENGE ? COURSE_SEED + (uint32_t)state->settings.target
                    : app_stairs_random(&game->random));
    build_steps(game);
    plan_wave(game);
    const bool lantern = mode == APP_GAME_MODE_LANTERN;
    state->lives = lantern ? APP_GAME_LIVES : 0;
    state->stage = lantern ? 1 : 0;
    state->light = lantern ? 1.0f : 0.0f;
    state->candle = 0;
    state->goal = 0;
    state->race_ticks = 0;
    state->ghost_step = 0;
    state->ghost_ticks = 0;
    if (lantern) {
        place_candle(game);
    } else if (mode == APP_GAME_MODE_CHALLENGE) {
        app_race_start(&game->race, state);
    }
    game->events |= APP_GAME_EVENT_START;
}

/* Where the current mode and difficulty or goal keep their best score. */
static uint32_t *stored_best(app_game_snapshot_t *state)
{
    switch (state->settings.mode) {
    case APP_GAME_MODE_LANTERN:
        return &state->lantern_best;
    case APP_GAME_MODE_CHALLENGE:
        return &state->records[state->settings.target].steps;
    default:
        return &state->bests[state->settings.difficulty];
    }
}

static void finish(struct app_game *game, app_game_cause_t cause)
{
    app_game_snapshot_t *state = &game->state;
    enter(game, APP_GAME_OVER);
    state->cause = cause;
    game->events |= APP_GAME_EVENT_OVER;
    if (state->settings.mode == APP_GAME_MODE_CHALLENGE) {
        state->new_best = app_race_finish(&game->race, state);
    } else if (state->score > state->best) {
        *stored_best(state) = state->score;
        state->new_best = true;
    }
    if (state->new_best) {
        state->best = *stored_best(state);
        game->events |= APP_GAME_EVENT_NEW_BEST;
    }
}

static void push_tide_back(app_game_snapshot_t *state, float steps)
{
    state->gap = fminf(state->gap + steps, (float)APP_GAME_MAX_GAP);
}

/* A miss, the water or the dark: the end, or in the lantern mode one life, or in
 * a challenge some time. */
static void fail(struct app_game *game, app_game_cause_t cause, int32_t slip)
{
    app_game_snapshot_t *state = &game->state;
    const bool challenge = state->settings.mode == APP_GAME_MODE_CHALLENGE;
    if (state->lives) {
        --state->lives;
    }
    if (!state->lives && !challenge) {
        finish(game, cause);
        return;
    }
    state->cause = cause;
    state->slip = slip;
    state->stun_ticks = to_ticks(game, challenge ? CHALLENGE_STUN_S : LIFE_STUN_S);
    state->tide_running = true;  /* also when the very first button was wrong */
    state->gap = fmaxf(state->gap, cause == APP_GAME_CAUSE_TIDE ? START_GAP : LIFE_GAP);
    if (cause == APP_GAME_CAUSE_DARK) {
        state->light = RELIT;
    }
    game->events |= APP_GAME_EVENT_STUMBLED;
}

static void select_difficulty(app_game_snapshot_t *state, app_game_difficulty_t difficulty)
{
    state->settings.difficulty = difficulty;
    state->best = *stored_best(state);
}

/* Stored values may come from a damaged or newer save. */
static app_game_settings_t checked(app_game_settings_t settings)
{
    if ((unsigned)settings.difficulty >= APP_GAME_DIFFICULTY_COUNT) {
        settings.difficulty = APP_GAME_NORMAL;
    }
    if (settings.volume > APP_GAME_LEVELS) {
        settings.volume = APP_GAME_LEVELS;
    }
    if (settings.brightness < 1 || settings.brightness > APP_GAME_LEVELS) {
        settings.brightness = APP_GAME_LEVELS;
    }
    if ((unsigned)settings.mode >= APP_GAME_MODE_COUNT) {
        settings.mode = APP_GAME_MODE_CLASSIC;
    }
    if (settings.target >= APP_GAME_TARGET_COUNT) {
        settings.target = 0;
    }
    if ((unsigned)settings.language >= APP_GAME_LANGUAGE_COUNT) {
        settings.language = APP_GAME_KOREAN;
    }
    return settings;
}

/* A game that was already moving gets a countdown before the water moves again. */
static void count_down(struct app_game *game)
{
    if (game->state.phase == APP_GAME_PLAYING && game->state.tide_running) {
        game->state.countdown_ticks = to_ticks(game, COUNTDOWN_S);
    }
}

static void close_settings(struct app_game *game)
{
    game->state.settings_open = false;
    game->state.unplugged = false;
    game->state.paused = false;
    game->state.countdown_ticks = 0;
}

static void go_on(struct app_game *game)
{
    close_settings(game);
    count_down(game);
}

/* Ends the game like giving up, so that its record counts, but skips the result. */
static void leave(struct app_game *game)
{
    close_settings(game);
    finish(game, APP_GAME_CAUSE_QUIT);
    enter(game, APP_GAME_TITLE);
    game->events = (game->events & ~(uint32_t)APP_GAME_EVENT_OVER) | APP_GAME_EVENT_MENU;
}

app_game_item_t app_game_settings_item(const app_game_snapshot_t *state, uint8_t row)
{
    const app_game_item_t missing = state->settings_open ? APP_GAME_ITEM_DIFFICULTY : APP_GAME_ITEM_LEAVE;
    return (app_game_item_t)(row < (int)missing ? row : row + 1);
}

static void next_item(app_game_snapshot_t *state)
{
    for (uint8_t row = 0; row + 1 < APP_GAME_SETTINGS_ROWS; ++row) {
        if (app_game_settings_item(state, row) == state->item) {
            state->item = app_game_settings_item(state, (uint8_t)(row + 1));
            return;
        }
    }
    state->item = app_game_settings_item(state, 0);
}

/* The right button on the settings screen; every value wraps around. */
static void use_item(struct app_game *game)
{
    app_game_snapshot_t *state = &game->state;
    app_game_settings_t *settings = &state->settings;
    switch (state->item) {
    case APP_GAME_ITEM_DIFFICULTY:
        select_difficulty(state, (app_game_difficulty_t)((settings->difficulty + 1) % APP_GAME_DIFFICULTY_COUNT));
        break;
    case APP_GAME_ITEM_VOLUME:
        settings->volume = (uint8_t)((settings->volume + 1) % (APP_GAME_LEVELS + 1));
        break;
    case APP_GAME_ITEM_BRIGHTNESS:
        settings->brightness = (uint8_t)(settings->brightness % APP_GAME_LEVELS + 1);
        break;
    case APP_GAME_ITEM_LANGUAGE:
        settings->language = (app_game_language_t)((settings->language + 1) % APP_GAME_LANGUAGE_COUNT);
        break;
    case APP_GAME_ITEM_LEAVE:
        leave(game);
        return;
    default:
        if (state->settings_open) {
            go_on(game);
        } else {
            enter(game, APP_GAME_TITLE);
        }
        game->events |= APP_GAME_EVENT_MENU;
        return;
    }
    game->events |= APP_GAME_EVENT_SETTING;
}

static void press_in_settings(struct app_game *game, bool turn)
{
    if (turn) {
        next_item(&game->state);
        game->events |= APP_GAME_EVENT_MENU;
    } else {
        use_item(game);
    }
}

static void open_menu(struct app_game *game, app_game_phase_t phase, uint32_t row)
{
    enter(game, phase);
    game->state.row = (uint8_t)row;
    game->events |= APP_GAME_EVENT_MENU;
}

static void choose(struct app_game *game, app_game_mode_t mode, uint8_t target)
{
    app_game_snapshot_t *state = &game->state;
    if (mode != state->settings.mode || target != state->settings.target) {
        state->settings.mode = mode;
        state->settings.target = target;
        state->best = *stored_best(state);
        game->events |= APP_GAME_EVENT_SETTING;
    }
    start(game);
}

/* The right button in the mode menu. */
static void use_mode_row(struct app_game *game)
{
    const app_game_snapshot_t *state = &game->state;
    if (state->row >= APP_GAME_MODE_COUNT) {
        enter(game, APP_GAME_TITLE);
        game->events |= APP_GAME_EVENT_MENU;
    } else if (state->row == APP_GAME_MODE_CHALLENGE) {
        open_menu(game, APP_GAME_TARGETS, state->settings.target);
    } else {
        choose(game, (app_game_mode_t)state->row, state->settings.target);
    }
}

/* The right button in the goal menu. */
static void use_target_row(struct app_game *game)
{
    if (game->state.row >= APP_GAME_TARGET_COUNT) {
        open_menu(game, APP_GAME_MODES, APP_GAME_MODE_CHALLENGE);
    } else {
        choose(game, APP_GAME_MODE_CHALLENGE, game->state.row);
    }
}

/* Side of the next step: -1 left, +1 right. */
static int32_t next_side(const struct app_game *game)
{
    const uint32_t score = game->state.score;
    return game->columns[(score + 1) % STEP_RING] - game->columns[score % STEP_RING];
}

static void climb(struct app_game *game, bool turn)
{
    app_game_snapshot_t *state = &game->state;
    const int32_t side = turn ? -state->facing : state->facing;
    const bool missed = next_side(game) != side;
    if (missed && (state->lives > 1 || state->settings.mode == APP_GAME_MODE_CHALLENGE)) {
        fail(game, APP_GAME_CAUSE_FELL, side);  /* Wick keeps the place and the direction */
        return;
    }
    state->facing = side;
    if (turn) {
        game->events |= APP_GAME_EVENT_TURN;
    }
    if (missed) {
        fail(game, APP_GAME_CAUSE_FELL, side);
        return;
    }
    ++state->score;
    state->step_ticks = 0;
    state->tide_running = true;
    game->events |= APP_GAME_EVENT_CLIMB;
    push_tide_back(state, 1.0f);
    build_steps(game);
    if (state->score % APP_GAME_BEACON_STEPS == 0) {
        push_tide_back(state, BEACON_PUSH);
        game->events |= APP_GAME_EVENT_BEACON;
    }
    if (state->settings.mode == APP_GAME_MODE_CHALLENGE) {
        app_race_climbed(&game->race, state);
        if (state->score == state->goal) {
            finish(game, APP_GAME_CAUSE_ARRIVED);
        }
        return;
    }
    if (state->settings.mode != APP_GAME_MODE_LANTERN) {
        return;
    }
    state->stage = (uint8_t)app_lantern_stage(state->score);
    if (state->score == state->candle) {
        state->light = 1.0f;
        place_candle(game);
        game->events |= APP_GAME_EVENT_CANDLE;
    }
    if (state->score % APP_GAME_LIFE_STEPS == 0 && state->lives < APP_GAME_LIVES) {
        ++state->lives;
        game->events |= APP_GAME_EVENT_LIFE_UP;
    }
}

app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *out_handle)
{
    if (!out_handle) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    *out_handle = NULL;
    if (!config || !config->tick_hz) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    struct app_game *game = calloc(1, sizeof(*game));
    if (!game) {
        return APP_GAME_NO_MEMORY;
    }
    game->tick_hz = config->tick_hz;
    game->random = config->seed ? config->seed : 1U;
    for (int i = 0; i < APP_GAME_DIFFICULTY_COUNT; ++i) {
        game->state.bests[i] = config->best[i];
    }
    game->state.lantern_best = config->lantern_best;
    game->state.settings = checked(config->settings);
    select_difficulty(&game->state, game->state.settings.difficulty);
    game->state.module_present = true;
    game->state.facing = 1;
    game->state.gap = START_GAP;
    *out_handle = game;
    return APP_GAME_OK;
}

void app_game_destroy(app_game_handle_t *handle)
{
    if (handle) {
        free(*handle);
        *handle = NULL;
    }
}

static void pause(struct app_game *game)
{
    game->state.paused = true;
    game->state.countdown_ticks = 0;
}

/* From the title, or over a running game. */
static void open_settings(struct app_game *game)
{
    app_game_snapshot_t *state = &game->state;
    if (state->phase == APP_GAME_PLAYING) {
        pause(game);
        state->settings_open = true;
        game->opened_at = state->tick;
    } else {
        enter(game, APP_GAME_SETTINGS);
    }
    state->item = app_game_settings_item(state, 0);
    game->events |= APP_GAME_EVENT_MENU;
}

/* The players may still be mashing the buttons when the settings appear over a game. */
static bool takes_buttons(const struct app_game *game)
{
    return game->state.tick - game->opened_at >= to_ticks(game, RESTART_GUARD_S);
}

void app_game_menu(app_game_handle_t game)
{
    if (!game) {
        return;
    }
    const app_game_snapshot_t *state = &game->state;
    if (state->settings_open) {
        if (takes_buttons(game)) {
            go_on(game);
            game->events |= APP_GAME_EVENT_MENU;
        }
    } else if (state->phase == APP_GAME_PLAYING || state->phase == APP_GAME_TITLE) {
        open_settings(game);
    } else {
        enter(game, APP_GAME_TITLE);
        game->events |= APP_GAME_EVENT_MENU;
    }
}

/* TURN in a paused challenge gives it up. */
static bool gives_up(const app_game_snapshot_t *state, bool turn)
{
    return turn && state->paused && state->phase == APP_GAME_PLAYING &&
           state->settings.mode == APP_GAME_MODE_CHALLENGE;
}

void app_game_press(app_game_handle_t game, app_game_button_t button)
{
    if (!game) {
        return;
    }
    const bool turn = button == APP_GAME_BUTTON_TURN;
    if (game->state.settings_open) {
        if (takes_buttons(game)) {
            press_in_settings(game, turn);
        }
        return;
    }
    if (gives_up(&game->state, turn)) {
        game->state.paused = false;
        finish(game, APP_GAME_CAUSE_QUIT);
        return;
    }
    if (frozen(&game->state)) {
        return;
    }
    switch (game->state.phase) {
    case APP_GAME_PLAYING:
        if (!game->state.stun_ticks) {
            climb(game, turn);
        }
        break;
    case APP_GAME_OVER:
        if (game->state.phase_ticks < to_ticks(game, RESTART_GUARD_S)) {
            break;
        }
        if (turn) {
            enter(game, APP_GAME_TITLE);
        } else {
            start(game);
        }
        break;
    case APP_GAME_SETTINGS:
        press_in_settings(game, turn);
        break;
    case APP_GAME_MODES:
        if (turn) {
            open_menu(game, APP_GAME_MODES, (game->state.row + 1U) % (APP_GAME_MODE_COUNT + 1));
        } else {
            use_mode_row(game);
        }
        break;
    case APP_GAME_TARGETS:
        if (turn) {
            open_menu(game, APP_GAME_TARGETS, (game->state.row + 1U) % (APP_GAME_TARGET_COUNT + 1));
        } else {
            use_target_row(game);
        }
        break;
    default:
        if (turn) {
            open_settings(game);
        } else {
            open_menu(game, APP_GAME_MODES, (uint32_t)game->state.settings.mode);
        }
        break;
    }
}

void app_game_pick(app_game_handle_t game, uint8_t row)
{
    if (!game) {
        return;
    }
    app_game_snapshot_t *state = &game->state;
    const bool settings = state->settings_open ? takes_buttons(game) : state->phase == APP_GAME_SETTINGS;
    if (settings && row < APP_GAME_SETTINGS_ROWS) {
        state->item = app_game_settings_item(state, row);
        use_item(game);
    } else if (state->phase == APP_GAME_MODES && row <= APP_GAME_MODE_COUNT) {
        state->row = row;
        use_mode_row(game);
    } else if (state->phase == APP_GAME_TARGETS && row <= APP_GAME_TARGET_COUNT) {
        state->row = row;
        use_target_row(game);
    }
}

void app_game_toggle_pause(app_game_handle_t game)
{
    if (!game || game->state.phase != APP_GAME_PLAYING || game->state.settings_open) {
        return;
    }
    if (game->state.paused) {
        go_on(game);
    } else {
        pause(game);
    }
}

void app_game_set_module(app_game_handle_t game, bool present)
{
    if (!game || game->state.module_present == present) {
        return;
    }
    app_game_snapshot_t *state = &game->state;
    state->module_present = present;
    if (state->phase != APP_GAME_PLAYING) {
        return;
    }
    if (!present) {
        state->unplugged = !state->paused;
        pause(game);
    } else if (state->settings_open) {
        state->unplugged = false;
    } else if (state->unplugged || !state->paused) {
        go_on(game);  /* the hands move between the screen and the buttons */
    }
}

static float wave_factor(const app_game_snapshot_t *state)
{
    switch (state->wave) {
    case APP_GAME_WAVE_SURGE:
        return DIFFICULTIES[state->settings.difficulty].surge;
    case APP_GAME_WAVE_EBB:
        return EBB_FACTOR;
    default:
        return 1.0f;
    }
}

static void update_wave(struct app_game *game)
{
    app_game_snapshot_t *state = &game->state;
    if (state->wave == APP_GAME_WAVE_CALM) {
        if (state->score < game->next_wave) {
            return;
        }
        plan_wave(game);
        state->wave = APP_GAME_WAVE_WARNING;
        game->events |= APP_GAME_EVENT_WAVE;
    } else if (--game->wave_ticks == 0) {
        state->wave = state->wave == APP_GAME_WAVE_EBB ? APP_GAME_WAVE_CALM
                      : (app_game_wave_t)(state->wave + 1);
    } else {
        return;
    }
    game->wave_ticks = to_ticks(game, WAVE_SECONDS[state->wave]);
}

static void raise_tide(struct app_game *game, float speed)
{
    app_game_snapshot_t *state = &game->state;
    state->gap -= speed / game->tick_hz;
    if (state->gap <= 0.0f) {
        state->gap = 0.0f;
        fail(game, APP_GAME_CAUSE_TIDE, 0);
    }
}

static void update_classic(struct app_game *game)
{
    const app_game_snapshot_t *state = &game->state;
    update_wave(game);
    raise_tide(game, app_game_tide_speed(state->settings.difficulty, state->score) * wave_factor(state));
}

static void update_lantern(struct app_game *game)
{
    app_game_snapshot_t *state = &game->state;
    state->light -= 1.0f / (app_lantern_burn_seconds(state->stage) * game->tick_hz);
    if (state->light <= 0.0f) {
        state->light = 0.0f;
        fail(game, APP_GAME_CAUSE_DARK, 0);
        return;
    }
    raise_tide(game, app_lantern_tide_speed(state->stage));
}

void app_game_update(app_game_handle_t game)
{
    if (!game) {
        return;
    }
    app_game_snapshot_t *state = &game->state;
    ++state->tick;
    if (!state->paused && state->countdown_ticks) {
        --state->countdown_ticks;
        return;
    }
    if (frozen(state)) {
        return;
    }
    ++state->phase_ticks;
    ++state->step_ticks;
    if (state->phase != APP_GAME_PLAYING || !state->tide_running) {
        return;
    }
    const app_game_mode_t mode = state->settings.mode;
    if (mode == APP_GAME_MODE_CHALLENGE) {
        app_race_tick(&game->race, state);  /* a stumble costs time */
    }
    if (state->stun_ticks) {
        --state->stun_ticks;
        return;
    }
    if (mode == APP_GAME_MODE_LANTERN) {
        update_lantern(game);
    } else if (mode == APP_GAME_MODE_CLASSIC) {
        update_classic(game);
    }
}

uint32_t app_game_take_events(app_game_handle_t game)
{
    if (!game) {
        return 0;
    }
    const uint32_t events = game->events;
    game->events = 0;
    return events;
}

app_game_snapshot_t app_game_read(app_game_handle_t game)
{
    return game ? game->state : (app_game_snapshot_t) {
        0
    };
}

bool app_game_step_column(app_game_handle_t game, uint32_t step, int32_t *out_column)
{
    if (!game || !out_column || step + APP_GAME_STEPS_BEHIND < game->state.score ||
            step > game->state.score + APP_GAME_STEPS_AHEAD || step > game->built) {
        return false;
    }
    *out_column = game->columns[step % STEP_RING];
    return true;
}

bool app_game_hint(app_game_handle_t game, app_game_button_t *out_button)
{
    if (!game || !out_button || game->state.phase != APP_GAME_PLAYING ||
            game->state.settings.mode != APP_GAME_MODE_CLASSIC || game->state.settings.difficulty != APP_GAME_GENTLE || frozen(&game->state)) {
        return false;
    }
    *out_button = next_side(game) == game->state.facing ? APP_GAME_BUTTON_CLIMB : APP_GAME_BUTTON_TURN;
    return true;
}

float app_game_tide_speed(app_game_difficulty_t difficulty, uint32_t step)
{
    if ((unsigned)difficulty >= APP_GAME_DIFFICULTY_COUNT) {
        difficulty = APP_GAME_NORMAL;
    }
    return DIFFICULTIES[difficulty].base +
           DIFFICULTIES[difficulty].gain * (1.0f - expf(-(float)step / TIDE_RAMP_STEPS));
}

bool app_game_load_run(app_game_handle_t game, uint8_t target, const uint16_t *step_ticks, uint32_t steps)
{
    if (!game || !app_race_load(&game->race, &game->state, target, step_ticks, steps)) {
        return false;
    }
    game->state.best = *stored_best(&game->state);
    return true;
}

const uint16_t *app_game_best_run(app_game_handle_t game, uint8_t target, uint32_t *out_steps)
{
    const bool known = game && target < APP_GAME_TARGET_COUNT && game->state.records[target].steps;
    *out_steps = known ? game->state.records[target].steps : 0;
    return known ? app_race_best(&game->race, target) : NULL;
}
