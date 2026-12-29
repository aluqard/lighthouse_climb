// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

/* Sine for waves and tones, error below 0.0005. The ESP32-S31 FPU is single
 * precision only, while the C library's sinf computes in double precision in
 * software: 2920 cycles per call, measured on the board. */
static inline float app_math_sin(float radians)
{
    const float turns = radians * 0.159154943f;
    float phase = turns - (float)(int32_t)(turns + (turns < 0 ? -.5f : .5f)); /* -0.5..0.5 */
    if (phase > .25f) {
        phase = .5f - phase;
    } else if (phase < -.25f) {
        phase = -.5f - phase;
    }
    const float x = phase * 6.28318531f;
    const float square = x * x;
    return x * (1 - square * (.166666667f - square * (.00833333333f - square * .000198412698f)));
}
