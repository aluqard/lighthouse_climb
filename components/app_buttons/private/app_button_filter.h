// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Turns a sampled contact level into single presses. A press needs two equal
 * samples, the release four, so contact bounce cannot count twice. */
enum { APP_BUTTON_PRESS_SAMPLES = 2, APP_BUTTON_RELEASE_SAMPLES = 4 };

typedef struct {
    bool down;      /* accepted level */
    uint8_t count;  /* consecutive samples that disagree with it */
} app_button_filter_t;

/* Starts as "down", so a button held while the module is plugged in is not a press. */
void app_button_filter_init(app_button_filter_t *filter);
/* Feed one sample; true exactly once per press. */
bool app_button_filter_feed(app_button_filter_t *filter, bool pressed);
