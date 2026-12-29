// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "../../app_game/include/app_game.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    APP_GAME_VIEW_WIDTH = 480,    /**< Pixels. */
    APP_GAME_VIEW_HEIGHT = 480,   /**< Pixels. */
    APP_GAME_VIEW_TICK_HZ = 60,   /**< Animation rates assume this update rate. */
};

typedef struct {
    bool known;       /**< False hides the battery. */
    bool charging;
    uint8_t percent;  /**< 0..100. */
} app_game_view_battery_t;

/** What a touch on the current screen means when there is no button module. */
typedef enum {
    APP_GAME_VIEW_TOUCH_NOTHING = 0,
    APP_GAME_VIEW_TOUCH_TURN,    /**< Press the left button. */
    APP_GAME_VIEW_TOUCH_CLIMB,   /**< Press the right button. */
    APP_GAME_VIEW_TOUCH_ROW,     /**< Pick this row of the menu. */
    APP_GAME_VIEW_TOUCH_RESUME,  /**< End the pause. */
} app_game_view_touch_kind_t;

typedef struct {
    app_game_view_touch_kind_t kind;
    uint8_t row;
} app_game_view_touch_t;

/** Draws the model; owns animation state and a cached backdrop, never rules.
 * Single owner, no hardware access. Contracts: ../README.md. */
typedef struct app_game_view *app_game_view_handle_t;

/** Allocates about 470 KiB. False (and a NULL handle) when out of memory. */
bool app_game_view_create(app_game_view_handle_t *out_handle);
void app_game_view_destroy(app_game_view_handle_t *handle);
/** Advance animations by one tick; events come from app_game_take_events(). */
void app_game_view_update(app_game_view_handle_t handle, app_game_handle_t game, uint32_t events);
/** Battery shown on the title and settings screens; unknown until the first call. */
void app_game_view_set_battery(app_game_view_handle_t handle, app_game_view_battery_t battery);
/** Meaning of a new touch at a pixel of the upright picture, as last updated. While climbing
 * its side lights up for a moment. */
app_game_view_touch_t app_game_view_touch(app_game_view_handle_t handle, int32_t x, int32_t y);
/** Draw one upright RGB565 frame of WIDTH x HEIGHT; stride is in pixels. */
void app_game_view_draw(app_game_view_handle_t handle, uint16_t *pixels, int32_t stride);

#ifdef __cplusplus
}
#endif
