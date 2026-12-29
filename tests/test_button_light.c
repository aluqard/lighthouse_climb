// SPDX-License-Identifier: Apache-2.0
#include "app_button_filter.h"
#include "app_button_light.h"
#include "check.h"

enum { NONE = 0, LEFT = 1, RIGHT = 2, BOTH = 3 };

typedef struct {
    app_button_filter_t filters[2];
    app_button_light_t light;
    int hint;
} rig_t;

static rig_t opened(void)
{
    rig_t rig = {.hint = APP_BUTTON_NO_HINT};
    app_button_filter_init(&rig.filters[0]);
    app_button_filter_init(&rig.filters[1]);
    return rig;
}

/* Hold the given buttons for some samples; returns the lights after the last one.
 * *out_lit counts the samples with any light. */
static unsigned hold(rig_t *rig, unsigned buttons, int samples, int *out_lit)
{
    unsigned shown = NONE;
    for (int i = 0; i < samples; ++i) {
        const bool pressed[2] = {
            app_button_filter_feed(&rig->filters[0], buttons & LEFT),
            app_button_filter_feed(&rig->filters[1], buttons & RIGHT),
        };
        const bool down[2] = {rig->filters[0].down, rig->filters[1].down};
        shown = app_button_light_feed(&rig->light, pressed, down, rig->hint);
        *out_lit += shown != NONE;
    }
    return shown;
}

static void dark_until_a_press(void)
{
    rig_t rig = opened();
    int lit = 0;
    CHECK(hold(&rig, NONE, 50, &lit) == NONE && lit == 0);
    /* Held while plugging in: not a press, so no light either. */
    rig = opened();
    CHECK(hold(&rig, LEFT, 50, &lit) == NONE && lit == 0);
}

static void each_button_is_lit_only_while_held(void)
{
    for (unsigned button = LEFT; button <= RIGHT; ++button) {
        rig_t rig = opened();
        int lit = 0;
        (void)hold(&rig, NONE, 10, &lit);
        CHECK(hold(&rig, button, 10, &lit) == button);
        CHECK(lit == 10 - APP_BUTTON_PRESS_SAMPLES + 1);
        CHECK(hold(&rig, NONE, 10, &lit) == NONE);
    }
}

static void both_buttons_have_their_own_light(void)
{
    rig_t rig = opened();
    int lit = 0;
    (void)hold(&rig, NONE, 10, &lit);
    CHECK(hold(&rig, LEFT, 10, &lit) == LEFT);
    CHECK(hold(&rig, BOTH, 10, &lit) == BOTH);
    CHECK(hold(&rig, RIGHT, 10, &lit) == RIGHT);
    CHECK(hold(&rig, NONE, 10, &lit) == NONE);
}

static void a_hint_is_the_only_light(void)
{
    rig_t rig = opened();
    int lit = 0;
    (void)hold(&rig, NONE, 10, &lit);
    rig.hint = 1;
    CHECK(hold(&rig, NONE, 10, &lit) == RIGHT && lit == 10);
    CHECK(hold(&rig, LEFT, 10, &lit) == RIGHT);
    rig.hint = 0;
    CHECK(hold(&rig, RIGHT, 1, &lit) == LEFT);
    /* Presses made during the hint are still tracked once it ends. */
    CHECK(hold(&rig, RIGHT, 10, &lit) == LEFT);
    rig.hint = APP_BUTTON_NO_HINT;
    CHECK(hold(&rig, RIGHT, 1, &lit) == RIGHT);
    CHECK(hold(&rig, NONE, 10, &lit) == NONE);
}

int main(void)
{
    dark_until_a_press();
    each_button_is_lit_only_while_held();
    both_buttons_have_their_own_light();
    a_hint_is_the_only_light();
    return check_report("button lights");
}
