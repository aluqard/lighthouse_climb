// SPDX-License-Identifier: Apache-2.0
#include "app_button_filter.h"
#include "check.h"

/* Feed a string of samples ('#' pressed, '.' released) and count the presses. */
static int feed(app_button_filter_t *filter, const char *samples)
{
    int presses = 0;
    for (; *samples; ++samples) {
        presses += app_button_filter_feed(filter, *samples == '#');
    }
    return presses;
}

static app_button_filter_t released(void)
{
    app_button_filter_t filter;
    app_button_filter_init(&filter);
    (void)feed(&filter, "....");
    return filter;
}

static void press_counts_on_the_second_sample(void)
{
    app_button_filter_t filter = released();
    CHECK(feed(&filter, "#") == 0);
    CHECK(feed(&filter, "#") == 1);
}

static void holding_is_one_press(void)
{
    app_button_filter_t filter = released();
    CHECK(feed(&filter, "##############################") == 1);
}

static void bounce_on_press_and_release_is_one_press(void)
{
    app_button_filter_t filter = released();
    CHECK(feed(&filter, "#.#.######.#..##...#....") == 1);
}

static void single_sample_noise_is_ignored(void)
{
    app_button_filter_t filter = released();
    CHECK(feed(&filter, "..#...#...#..") == 0);
}

static void fast_taps_all_count(void)
{
    app_button_filter_t filter = released();
    /* 5 ms samples: 25 ms down, 25 ms up = 20 presses per second. */
    CHECK(feed(&filter, "#####.....#####.....#####.....#####.....") == 4);
}

static void button_held_while_plugging_in_is_not_a_press(void)
{
    app_button_filter_t filter;
    app_button_filter_init(&filter);
    CHECK(feed(&filter, "##########") == 0);
    CHECK(feed(&filter, "....##") == 1);
}

int main(void)
{
    press_counts_on_the_second_sample();
    holding_is_one_press();
    bounce_on_press_and_release_is_one_press();
    single_sample_noise_is_ignored();
    fast_taps_all_count();
    button_held_while_plugging_in_is_not_a_press();
    return check_report("button filter");
}
