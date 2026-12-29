// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Sound cues and vibration. Called from the game loop only.
 * Missing audio hardware leaves the game silent, never stopped. */
typedef enum {
    APP_FEEDBACK_CLIMB = 0,
    APP_FEEDBACK_TURN,
    APP_FEEDBACK_BEACON,
    APP_FEEDBACK_WAVE,
    APP_FEEDBACK_OVER,
    APP_FEEDBACK_NEW_BEST,
    APP_FEEDBACK_START,
    APP_FEEDBACK_CANDLE,
    APP_FEEDBACK_LIFE_LOST,
    APP_FEEDBACK_LIFE_UP,
    APP_FEEDBACK_CUE_COUNT,
} app_feedback_cue_t;

/** Volume 0 (silent)..1. */
void app_feedback_start(float volume);
void app_feedback_stop(void);
/** 0 (silent)..1. Sound only; vibration stays on. */
void app_feedback_set_volume(float volume);
void app_feedback_play(app_feedback_cue_t cue);

#ifdef __cplusplus
}
#endif
