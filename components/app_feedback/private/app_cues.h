// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "../include/app_feedback.h"

/* Synthesizes the sound cues; no recordings are used. Output is mono PCM. */
enum { APP_CUES_RATE_HZ = 24000 };

/* Length of a cue in samples. */
size_t app_cues_samples(app_feedback_cue_t cue);
/* Write app_cues_samples(cue) samples. */
void app_cues_render(app_feedback_cue_t cue, int16_t *output);
