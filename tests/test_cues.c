// SPDX-License-Identifier: Apache-2.0
#include <stdlib.h>
#include "app_cues.h"
#include "check.h"

enum { CAPACITY = APP_CUES_RATE_HZ * 2, CANARY = 12345 };

static int16_t s_output[CAPACITY + 1];

static void cues_are_audible_bounded_and_free_of_clicks(void)
{
    for (int cue = 0; cue < APP_FEEDBACK_CUE_COUNT; ++cue) {
        const size_t samples = app_cues_samples((app_feedback_cue_t)cue);
        CHECK(samples > APP_CUES_RATE_HZ / 25 && samples < APP_CUES_RATE_HZ);
        if (!samples || samples > CAPACITY) {
            continue;
        }
        s_output[samples] = CANARY;
        app_cues_render((app_feedback_cue_t)cue, s_output);
        CHECK(s_output[samples] == CANARY);
        int peak = 0;
        for (size_t i = 0; i < samples; ++i) {
            peak = abs(s_output[i]) > peak ? abs(s_output[i]) : peak;
        }
        CHECK(peak > 2500 && peak < 26000);
        CHECK(abs(s_output[0]) < 400 && abs(s_output[samples - 1]) < 400);
    }
}

static void step_sounds_are_short_enough_to_repeat(void)
{
    CHECK(app_cues_samples(APP_FEEDBACK_CLIMB) > 0);
    CHECK(app_cues_samples(APP_FEEDBACK_CLIMB) < APP_CUES_RATE_HZ / 10);
    CHECK(app_cues_samples(APP_FEEDBACK_TURN) > 0);
    CHECK(app_cues_samples(APP_FEEDBACK_TURN) < APP_CUES_RATE_HZ / 10);
}

int main(void)
{
    cues_are_audible_bounded_and_free_of_clicks();
    step_sounds_are_short_enough_to_repeat();
    return check_report("sound cues");
}
