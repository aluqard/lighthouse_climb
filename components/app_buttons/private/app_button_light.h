// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>

/* Chooses which buttons are lit: the hinted one alone, else every held one. */
enum { APP_BUTTON_NO_HINT = -1 };

typedef struct {
    bool held[2];  /* pressed since the module was opened and not released */
} app_button_light_t;

/* `pressed` marks buttons whose press was just counted, `down` accepted levels.
 * `hint` is a button index or APP_BUTTON_NO_HINT. Returns one bit per lit button,
 * bit 0 for button 0. Start from a zeroed struct. */
unsigned app_button_light_feed(app_button_light_t *light, const bool pressed[2], const bool down[2], int hint);
