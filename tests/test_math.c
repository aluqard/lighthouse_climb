// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include "app_math.h"
#include "check.h"

static void sine_is_close_to_the_library(void)
{
    float worst = 0;
    for (int i = -40000; i <= 40000; ++i) {
        const float angle = (float)i * .001f;
        worst = fmaxf(worst, fabsf(app_math_sin(angle) - (float)sin((double)angle)));
    }
    CHECK(worst < .0005f);
}

static void sine_stays_bounded_after_an_hour_of_waves(void)
{
    /* The fastest animation turns 17 radians per second. */
    float worst = 0, peak = 0;
    for (int i = 0; i < 20000; ++i) {
        const float angle = 3600.0f * 17 - (float)i * .37f;
        const float value = app_math_sin(angle);
        worst = fmaxf(worst, fabsf(value - (float)sin((double)angle)));
        peak = fmaxf(peak, fabsf(value));
    }
    CHECK(worst < .01f);
    CHECK(peak <= 1.0005f);
}

int main(void)
{
    sine_is_close_to_the_library();
    sine_stays_bounded_after_an_hour_of_waves();
    return check_report("math");
}
