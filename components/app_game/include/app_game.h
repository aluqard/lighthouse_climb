// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Lighthouse Climb rules: opaque model owned by one loop; no concurrent or ISR access.
 * No drawing, hardware or clock access. Contracts: ../README.md. */
typedef struct app_game *app_game_handle_t;

typedef enum {
    APP_GAME_OK = 0,
    APP_GAME_INVALID_ARGUMENT,
    APP_GAME_NO_MEMORY,
} app_game_err_t;

typedef enum {
    APP_GAME_TITLE = 0,
    APP_GAME_PLAYING,
    APP_GAME_OVER,
    APP_GAME_SETTINGS,         /**< Opened from the title; for those during a game see settings_open. */
    APP_GAME_MODES,            /**< Mode menu between the title and a game. */
    APP_GAME_TARGETS,          /**< Goal menu of the challenge mode. */
} app_game_phase_t;

typedef enum {
    APP_GAME_MODE_CLASSIC = 0,  /**< One miss ends the game; the only mode with difficulties. */
    APP_GAME_MODE_LANTERN,      /**< Lives, five stages, and a light that candles renew. */
    APP_GAME_MODE_CHALLENGE,    /**< A race to a goal against the ghost of the best run. */
    APP_GAME_MODE_COUNT,
} app_game_mode_t;

/** How fast the water rises and how hard the big waves push. */
typedef enum {
    APP_GAME_GENTLE = 0,
    APP_GAME_NORMAL,
    APP_GAME_ROUGH,
    APP_GAME_DIFFICULTY_COUNT,
} app_game_difficulty_t;

/** Language of the texts. The rules do not use it, but it is one of the settings. */
typedef enum {
    APP_GAME_KOREAN = 0,
    APP_GAME_ENGLISH,
    APP_GAME_CHINESE,          /**< Simplified. */
    APP_GAME_JAPANESE,
    APP_GAME_LANGUAGE_COUNT,
} app_game_language_t;

/** Rows of the settings screen, top to bottom. DIFFICULTY is missing during a game, because
 * records belong to a difficulty; LEAVE is there only during a game. */
typedef enum {
    APP_GAME_ITEM_DIFFICULTY = 0,
    APP_GAME_ITEM_VOLUME,
    APP_GAME_ITEM_BRIGHTNESS,
    APP_GAME_ITEM_LANGUAGE,
    APP_GAME_ITEM_LEAVE,       /**< End the game and go to the title. */
    APP_GAME_ITEM_BACK,        /**< To the title, or on with the game. */
    APP_GAME_ITEM_COUNT,
    APP_GAME_SETTINGS_ROWS = APP_GAME_ITEM_COUNT - 1,
} app_game_item_t;

typedef enum {
    APP_GAME_BUTTON_TURN = 0,  /**< Flip the facing direction and climb one step. */
    APP_GAME_BUTTON_CLIMB,     /**< Climb one step in the facing direction. */
} app_game_button_t;

typedef enum {
    APP_GAME_CAUSE_NONE = 0,
    APP_GAME_CAUSE_FELL,       /**< Climbed where there is no step. */
    APP_GAME_CAUSE_TIDE,       /**< The water reached Wick's feet. */
    APP_GAME_CAUSE_DARK,       /**< The lantern went out. */
    APP_GAME_CAUSE_ARRIVED,    /**< Reached the goal of a challenge. */
    APP_GAME_CAUSE_QUIT,       /**< Gave up a paused challenge. */
} app_game_cause_t;

typedef enum {
    APP_GAME_WAVE_CALM = 0,
    APP_GAME_WAVE_WARNING,     /**< Announced; normal speed. */
    APP_GAME_WAVE_SURGE,       /**< Water rises faster. */
    APP_GAME_WAVE_EBB,         /**< Water rises slower. */
} app_game_wave_t;

/** One-shot events, combined as bits by app_game_take_events(). */
enum {
    APP_GAME_EVENT_START = 1U << 0,
    APP_GAME_EVENT_CLIMB = 1U << 1,
    APP_GAME_EVENT_TURN = 1U << 2,
    APP_GAME_EVENT_BEACON = 1U << 3,
    APP_GAME_EVENT_WAVE = 1U << 4,
    APP_GAME_EVENT_OVER = 1U << 5,
    APP_GAME_EVENT_NEW_BEST = 1U << 6,
    APP_GAME_EVENT_SETTING = 1U << 7,  /**< A setting changed; apply and store it. */
    APP_GAME_EVENT_MENU = 1U << 8,     /**< A menu opened, closed or moved to another row. */
    APP_GAME_EVENT_STUMBLED = 1U << 9,  /**< Lost a life or time, and goes on; the last life sends OVER. */
    APP_GAME_EVENT_LIFE_UP = 1U << 10,
    APP_GAME_EVENT_CANDLE = 1U << 11,  /**< The lantern burns brightly again. */
};

enum {
    APP_GAME_MAX_GAP = 10,       /**< Steps; the lead over the water is capped here. */
    APP_GAME_BEACON_STEPS = 50,  /**< Steps between beacons. */
    APP_GAME_STEPS_BEHIND = 16,  /**< Steps below Wick that stay readable. */
    APP_GAME_STEPS_AHEAD = 16,   /**< Steps above Wick that stay readable. */
    APP_GAME_LEVELS = 5,         /**< Highest volume and brightness level. */
    APP_GAME_LIVES = 3,          /**< Most lives in the lantern mode, and the first ones. */
    APP_GAME_STAGES = 5,         /**< Stages of the lantern mode, one per BEACON_STEPS. */
    APP_GAME_LIFE_STEPS = 100,   /**< Steps between healed lives. */
    APP_GAME_TARGET_COUNT = 5,   /**< Goals of the challenge mode. */
    APP_GAME_TARGET_STEPS = 200,  /**< Goal n is (n + 1) times this. */
};

typedef struct {
    app_game_difficulty_t difficulty;
    uint8_t volume;      /**< 0 (off)..APP_GAME_LEVELS. */
    uint8_t brightness;  /**< 1..APP_GAME_LEVELS; the screen never goes dark. */
    app_game_mode_t mode;  /**< Mode of the last game. */
    uint8_t target;        /**< Goal of the challenge mode, 0..APP_GAME_TARGET_COUNT - 1. */
    app_game_language_t language;
} app_game_settings_t;

typedef struct {
    uint32_t seed;     /**< Any value; equal seeds and inputs give equal games. */
    uint16_t tick_hz;  /**< Updates per second, 1..1000. */
    uint32_t best[APP_GAME_DIFFICULTY_COUNT];  /**< Stored best scores, steps. */
    uint32_t lantern_best;         /**< Stored best score of the lantern mode, steps. */
    app_game_settings_t settings;  /**< Stored settings; values out of range become the default. */
} app_game_config_t;

/** Result of a challenge; steps 0 = none. Higher is better, then faster. */
typedef struct {
    uint32_t steps;
    uint32_t ticks;  /**< Updates from the first press to the last climb. */
} app_game_run_t;

typedef struct {
    app_game_phase_t phase;
    app_game_cause_t cause;
    app_game_wave_t wave;
    uint32_t score;            /**< Steps climbed. */
    uint32_t best;             /**< Best score of the current mode and difficulty, steps; updated when a game ends. */
    uint32_t bests[APP_GAME_DIFFICULTY_COUNT];
    uint32_t lantern_best;
    int32_t facing;            /**< -1 left, +1 right. */
    float gap;                 /**< Steps between Wick's feet and the water. */
    uint32_t tick;             /**< Update count, wraps modulo 2^32. */
    uint32_t phase_ticks;      /**< Updates since the phase began. */
    uint32_t step_ticks;       /**< Updates since the last climbed step. */
    uint32_t countdown_ticks;  /**< Updates until a frozen game continues; 0 = running. */
    bool tide_running;         /**< False until the first climb of a game. */
    bool paused;
    bool settings_open;        /**< The settings lie over the paused game; the phase stays PLAYING. */
    bool module_present;       /**< False: played by touch. */
    bool unplugged;            /**< Paused because the module left; ends when it returns. */
    bool new_best;             /**< The finished game beat the stored best. */
    app_game_settings_t settings;
    app_game_item_t item;      /**< Selected settings row. */
    uint8_t row;               /**< Selected row of the mode or goal menu: an app_game_mode_t or goal, then "back". */
    uint32_t stun_ticks;       /**< Updates until a stumbled Wick can move again; 0 = free. */
    int32_t slip;              /**< Side of the missing step Wick stumbled at, 0 = none. */
    /* Lantern mode only, zero in the other modes. */
    uint8_t lives;             /**< 0..APP_GAME_LIVES. */
    uint8_t stage;             /**< 1..APP_GAME_STAGES. */
    float light;               /**< 0 (out)..1 (bright). */
    uint32_t candle;           /**< Step of the next candle. */
    /* Challenge mode. The ghost has the same stairs and repeats the best run. */
    app_game_run_t records[APP_GAME_TARGET_COUNT];  /**< Best runs, in every mode. */
    app_game_run_t rival;      /**< The record this game races against. */
    uint32_t goal;             /**< Steps to climb, 0 in the other modes. */
    uint32_t race_ticks;       /**< The clock; runs from the first press. */
    uint32_t ghost_step;       /**< Step the ghost stands on. */
    uint32_t ghost_ticks;      /**< Updates since the ghost's last climb. */
} app_game_snapshot_t;

/** Create a caller-owned model on the title screen, module present.
 * Clears *out_handle on failure. */
app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *out_handle);
/** Free the model and clear the handle; NULL pointer/handle is a no-op. */
void app_game_destroy(app_game_handle_t *handle);

/** One button press (never a held level). Ignored while frozen, except that TURN
 * gives up a paused challenge. */
void app_game_press(app_game_handle_t handle, app_game_button_t button);
/** Pause or resume a running game; no effect in other phases. */
void app_game_toggle_pause(app_game_handle_t handle);
/** Use a row of the settings, mode or goal menu directly, as a touch does; other rows and
 * phases ignore it. */
void app_game_pick(app_game_handle_t handle, uint8_t row);
/** The menu button. Opens the settings from the title and, over the paused game, from a game;
 * again closes them. The other menus and a finished game lead to the title. */
void app_game_menu(app_game_handle_t handle);
/** The item in a row (0..APP_GAME_SETTINGS_ROWS - 1) of the settings in this state. */
app_game_item_t app_game_settings_item(const app_game_snapshot_t *state, uint8_t row);
/** Report the button module. A missing module freezes the game. */
void app_game_set_module(app_game_handle_t handle, bool present);
/** Advance one fixed tick. */
void app_game_update(app_game_handle_t handle);

/** Hand over a stored best run: the ticks before each climb. Call right after
 * create. False for an unknown goal or a length outside 1..goal. */
bool app_game_load_run(app_game_handle_t handle, uint8_t target, const uint16_t *step_ticks, uint32_t steps);
/** The best run of a goal, for storing; valid until the next call that changes
 * the model. NULL and *out_steps = 0 when there is none. */
const uint16_t *app_game_best_run(app_game_handle_t handle, uint8_t target, uint32_t *out_steps);

/** Return and clear the pending event bits. */
uint32_t app_game_take_events(app_game_handle_t handle);
/** Value snapshot; NULL returns all zeros. */
app_game_snapshot_t app_game_read(app_game_handle_t handle);
/** Column of a step (one column = one step sideways, step 0 is column 0).
 * False outside [score - STEPS_BEHIND, score + STEPS_AHEAD]. */
bool app_game_step_column(app_game_handle_t handle, uint32_t step, int32_t *out_column);
/** The button that keeps Wick on the stairs, for games that help the player.
 * False unless a gentle game is running and not frozen. */
bool app_game_hint(app_game_handle_t handle, app_game_button_t *out_button);
/** Calm water speed at a height, steps per second. */
float app_game_tide_speed(app_game_difficulty_t difficulty, uint32_t step);

#ifdef __cplusplus
}
#endif
