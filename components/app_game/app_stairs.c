// SPDX-License-Identifier: Apache-2.0
#include "private/app_stairs.h"

enum { MIX_HEIGHT = 300 };  /* height where the group mix stops changing */

/* Relative group weights at the bottom and from MIX_HEIGHT on. */
static const uint8_t WEIGHTS[APP_STAIRS_KIND_COUNT][2] = {
    [APP_STAIRS_STRAIGHT] = {6, 2},
    [APP_STAIRS_ZIGZAG] = {1, 3},
    [APP_STAIRS_PAIRS] = {2, 3},
    [APP_STAIRS_HOOK] = {1, 4},
};

uint32_t app_stairs_random(uint32_t *state)
{
    uint32_t value = *state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return *state = value;
}

static uint32_t between(app_stairs_t *stairs, uint32_t low, uint32_t high)
{
    return low + app_stairs_random(&stairs->random) % (high - low + 1);
}

static app_stairs_kind_t pick_kind(app_stairs_t *stairs, uint32_t height)
{
    const uint32_t mix = height < MIX_HEIGHT ? height : MIX_HEIGHT;
    uint32_t weights[APP_STAIRS_KIND_COUNT];
    uint32_t total = 0;
    for (int kind = 0; kind < APP_STAIRS_KIND_COUNT; ++kind) {
        weights[kind] = kind == (int)stairs->kind ? 0
                        : WEIGHTS[kind][0] * (MIX_HEIGHT - mix) + WEIGHTS[kind][1] * mix;
        total += weights[kind];
    }
    uint32_t ticket = app_stairs_random(&stairs->random) % total;
    int kind = 0;
    while (ticket >= weights[kind]) {
        ticket -= weights[kind++];
    }
    return (app_stairs_kind_t)kind;
}

static void fill(app_stairs_t *stairs, uint32_t count, uint8_t length)
{
    stairs->run_count = (uint8_t)count;
    for (uint32_t i = 0; i < count; ++i) {
        stairs->runs[i] = length;
    }
}

static void begin_group(app_stairs_t *stairs, app_stairs_kind_t kind)
{
    stairs->kind = kind;
    stairs->run_index = 0;
    ++stairs->groups;
    switch (kind) {
    case APP_STAIRS_ZIGZAG:
        fill(stairs, between(stairs, 3, 6), 1);
        break;
    case APP_STAIRS_PAIRS:
        fill(stairs, between(stairs, 2, 4), 2);
        break;
    case APP_STAIRS_HOOK:
        fill(stairs, 2 * between(stairs, 1, 2), 3);
        for (int i = 1; i < stairs->run_count; i += 2) {
            stairs->runs[i] = 1;
        }
        break;
    default:
        fill(stairs, 1, (uint8_t)between(stairs, 3, APP_STAIRS_LONGEST_RUN));
        break;
    }
    stairs->run_left = stairs->runs[0];
}

void app_stairs_init(app_stairs_t *stairs, uint32_t seed)
{
    *stairs = (app_stairs_t) {
        .random = seed * 2654435761U + 1U,
        .direction = -1, /* the first group turns to the right */
    };
    if (!stairs->random) {
        stairs->random = 1;
    }
}

int32_t app_stairs_next(app_stairs_t *stairs, uint32_t height)
{
    if (!stairs->run_left) {
        if (!stairs->groups) {
            begin_group(stairs, APP_STAIRS_STRAIGHT);
        } else if (++stairs->run_index < stairs->run_count) {
            stairs->run_left = stairs->runs[stairs->run_index];
        } else {
            begin_group(stairs, pick_kind(stairs, height));
        }
        stairs->direction = -stairs->direction;
    }
    --stairs->run_left;
    return stairs->direction;
}
