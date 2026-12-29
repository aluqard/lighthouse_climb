// SPDX-License-Identifier: Apache-2.0
#include "private/app_button_filter.h"

void app_button_filter_init(app_button_filter_t *filter)
{
    filter->down = true;
    filter->count = 0;
}

bool app_button_filter_feed(app_button_filter_t *filter, bool pressed)
{
    if (pressed == filter->down) {
        filter->count = 0;
        return false;
    }
    ++filter->count;
    if (filter->count < (pressed ? APP_BUTTON_PRESS_SAMPLES : APP_BUTTON_RELEASE_SAMPLES)) {
        return false;
    }
    filter->down = pressed;
    filter->count = 0;
    return pressed;
}
