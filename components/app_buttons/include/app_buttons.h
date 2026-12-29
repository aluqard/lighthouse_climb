// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** The two mechanical buttons of the Interaction module in the right slot, and the board's
 * own button.
 * One background task owns the module; these calls belong to the game loop.
 * The LED beneath a button lights up by itself while it is held, unless a hint is shown.
 * Contracts: ../README.md. */
typedef enum {
    APP_BUTTON_LEFT = 0,   /**< Left as seen with the module below the screen. */
    APP_BUTTON_RIGHT,
    APP_BUTTON_HOME,      /**< The board's AI button; has no LED, never a hint. Works without the module. */
} app_button_t;

typedef enum {
    APP_BUTTONS_SEARCHING = 0,  /**< Just started; the module may still appear. */
    APP_BUTTONS_READY,
    APP_BUTTONS_MISSING,
} app_buttons_status_t;

/** Start searching for the module. False when the task cannot be created. */
bool app_buttons_start(void);
/** Stop the task and release the module; waits up to 2 s. */
void app_buttons_stop(void);
app_buttons_status_t app_buttons_status(void);
/** Take the oldest unread press; false when there is none. Never blocks. */
bool app_buttons_take(app_button_t *out_button);
/** Light only the LED beneath this button until the hint is changed or cleared. */
void app_buttons_show_hint(app_button_t button);
void app_buttons_clear_hint(void);
/** Simulator keyboard (action codes of the Engine Host); no effect on the device. */
void app_buttons_host_action(int32_t code, bool pressed);

#ifdef __cplusplus
}
#endif
