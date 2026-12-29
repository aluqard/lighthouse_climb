// SPDX-License-Identifier: Apache-2.0
#include "app_stairs.h"
#include "check.h"

enum { STEPS = 20000 };

static void same_seed_gives_same_stairs(void)
{
    app_stairs_t a, b, c;
    app_stairs_init(&a, 7);
    app_stairs_init(&b, 7);
    app_stairs_init(&c, 8);
    int different = 0;
    for (uint32_t i = 0; i < 500; ++i) {
        const int32_t direction = app_stairs_next(&a, i);
        CHECK(direction == 1 || direction == -1);
        CHECK(direction == app_stairs_next(&b, i));
        different += direction != app_stairs_next(&c, i);
    }
    CHECK(different > 50);
}

static void opens_with_a_straight_run_to_the_right(void)
{
    for (uint32_t seed = 0; seed < 50; ++seed) {
        app_stairs_t stairs;
        app_stairs_init(&stairs, seed);
        for (uint32_t i = 0; i < 3; ++i) {
            CHECK(app_stairs_next(&stairs, i) == 1);
        }
        CHECK(stairs.kind == APP_STAIRS_STRAIGHT);
    }
}

static void groups_never_repeat_and_all_appear(void)
{
    app_stairs_t stairs;
    app_stairs_init(&stairs, 3);
    int seen[APP_STAIRS_KIND_COUNT] = {0};
    uint32_t groups = 0;
    app_stairs_kind_t last = APP_STAIRS_KIND_COUNT;
    for (uint32_t i = 0; i < STEPS; ++i) {
        (void)app_stairs_next(&stairs, i);
        if (stairs.groups != groups) {
            CHECK(stairs.kind != last);
            last = stairs.kind;
            groups = stairs.groups;
            ++seen[stairs.kind];
        }
    }
    for (int kind = 0; kind < APP_STAIRS_KIND_COUNT; ++kind) {
        CHECK(seen[kind] > 100);
    }
}

static void runs_stay_readable(void)
{
    app_stairs_t stairs;
    app_stairs_init(&stairs, 11);
    int histogram[APP_STAIRS_LONGEST_RUN + 1] = {0};
    int32_t previous = app_stairs_next(&stairs, 0);
    int run = 1;
    for (uint32_t i = 1; i < STEPS; ++i) {
        const int32_t direction = app_stairs_next(&stairs, i);
        if (direction == previous) {
            ++run;
            CHECK(run <= APP_STAIRS_LONGEST_RUN);
            continue;
        }
        if (run <= APP_STAIRS_LONGEST_RUN) {
            ++histogram[run];
        }
        run = 1;
        previous = direction;
    }
    for (int length = 1; length <= APP_STAIRS_LONGEST_RUN; ++length) {
        CHECK(histogram[length] > 0);
    }
}

static int turns(uint32_t height)
{
    app_stairs_t stairs;
    app_stairs_init(&stairs, 5);
    int count = 0;
    int32_t previous = 1;
    for (int i = 0; i < STEPS; ++i) {
        const int32_t direction = app_stairs_next(&stairs, height);
        count += direction != previous;
        previous = direction;
    }
    return count;
}

static void higher_stairs_turn_more_often(void)
{
    CHECK(turns(400) > turns(0) + STEPS / 50);
}

int main(void)
{
    same_seed_gives_same_stairs();
    opens_with_a_straight_run_to_the_right();
    groups_never_repeat_and_all_appear();
    runs_stay_readable();
    higher_stairs_turn_more_often();
    return check_report("stairs");
}
