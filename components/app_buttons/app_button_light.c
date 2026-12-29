// SPDX-License-Identifier: Apache-2.0
#include "private/app_button_light.h"

unsigned app_button_light_feed(app_button_light_t *light, const bool pressed[2], const bool down[2], int hint)
{
    unsigned lit = 0;
    for (int i = 0; i < 2; ++i) {
        light->held[i] = pressed[i] || (light->held[i] && down[i]);
        lit |= (unsigned)light->held[i] << i;
    }
    return hint == APP_BUTTON_NO_HINT ? lit : 1U << hint;
}
