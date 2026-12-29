// SPDX-License-Identifier: Apache-2.0
#include "private/app_cues.h"
#include <math.h>
#include <stdbool.h>
#include "../app_math/include/app_math.h"

enum { MAX_TONES = 4 };

typedef struct {
    uint16_t from_hz, to_hz;  /* glides between them */
    uint16_t ms;              /* 0 ends the list */
    uint8_t level;            /* percent of full scale */
    bool noise;               /* filtered noise instead of a tone */
} tone_t;

static const tone_t CUES[APP_FEEDBACK_CUE_COUNT][MAX_TONES] = {
    [APP_FEEDBACK_CLIMB] = {{520, 700, 65, 26, false}},
    [APP_FEEDBACK_TURN] = {{700, 470, 65, 26, false}},
    [APP_FEEDBACK_BEACON] = {{523, 523, 90, 34, false}, {659, 659, 90, 34, false},
                             {784, 784, 90, 34, false}, {1047, 1047, 300, 36, false}},
    [APP_FEEDBACK_WAVE] = {{900, 220, 320, 50, true}, {220, 700, 420, 50, true}},
    [APP_FEEDBACK_OVER] = {{392, 392, 130, 36, false}, {330, 330, 130, 36, false},
                           {262, 130, 480, 40, false}},
    [APP_FEEDBACK_NEW_BEST] = {{784, 784, 100, 34, false}, {784, 784, 100, 34, false},
                               {1047, 1047, 140, 36, false}, {1319, 1319, 380, 36, false}},
    [APP_FEEDBACK_START] = {{440, 440, 80, 30, false}, {660, 660, 160, 32, false}},
    [APP_FEEDBACK_CANDLE] = {{784, 988, 70, 32, false}, {988, 1319, 80, 34, false},
                             {1319, 1568, 100, 36, false}, {2093, 2093, 420, 30, false}},
    [APP_FEEDBACK_LIFE_LOST] = {{440, 262, 160, 38, false}, {262, 165, 260, 40, false}},
    [APP_FEEDBACK_LIFE_UP] = {{659, 659, 90, 34, false}, {880, 880, 90, 34, false}, {1319, 1319, 320, 36, false}},
};

static const float FULL_SCALE = 32000.0f;
static const float ATTACK_S = 0.004f;
static const float RELEASE_S = 0.012f;
static const float TWO_PI = 6.2831853f;

static size_t tone_samples(const tone_t *tone)
{
    return (size_t)tone->ms * APP_CUES_RATE_HZ / 1000U;
}

size_t app_cues_samples(app_feedback_cue_t cue)
{
    size_t samples = 0;
    for (int i = 0; i < MAX_TONES; ++i) {
        samples += tone_samples(&CUES[cue][i]);
    }
    return samples;
}

static float envelope(size_t position, size_t length, bool noise)
{
    const float at = (float)position / APP_CUES_RATE_HZ;
    const float left = (float)(length - 1 - position) / APP_CUES_RATE_HZ;
    const float decay = noise ? 1.0f : expf(-2.2f * (float)position / (float)length);
    return decay * fminf(1.0f, at / ATTACK_S) * fminf(1.0f, left / RELEASE_S);
}

static void render_tone(const tone_t *tone, int16_t *output)
{
    const size_t length = tone_samples(tone);
    float phase = 0, low = 0;
    uint32_t random = 0x1234567U;
    for (size_t i = 0; i < length; ++i) {
        const float progress = (float)i / (float)length;
        const float hz = tone->from_hz + ((float)tone->to_hz - tone->from_hz) * progress;
        const float step = TWO_PI * hz / APP_CUES_RATE_HZ;
        float value;
        if (tone->noise) {
            /* One-pole low-pass; hz is its corner, the gain restores loudness. */
            random = random * 1664525U + 1013904223U;
            const float white = (float)(random >> 16) / 32768.0f - 1.0f;
            low += (white - low) * fminf(1.0f, step);
            value = fmaxf(-1.0f, fminf(1.0f, low * 2.0f));
        } else {
            phase += step;
            if (phase > TWO_PI) {
                phase -= TWO_PI;
            }
            value = .8f * app_math_sin(phase) + .2f * app_math_sin(2 * phase);
        }
        output[i] = (int16_t)(value * envelope(i, length, tone->noise) * tone->level / 100.0f * FULL_SCALE);
    }
}

void app_cues_render(app_feedback_cue_t cue, int16_t *output)
{
    for (int i = 0; i < MAX_TONES; ++i) {
        render_tone(&CUES[cue][i], output);
        output += tone_samples(&CUES[cue][i]);
    }
}
