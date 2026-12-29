// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

/* Stair generator. Steps come in named groups instead of independent coin
 * flips, so a run has a rhythm the player can read. Every group starts with a
 * turn, which keeps the groups apart. */
typedef enum {
    APP_STAIRS_STRAIGHT = 0,  /* one run of 3..7 */
    APP_STAIRS_ZIGZAG,        /* 3..6 runs of 1 */
    APP_STAIRS_PAIRS,         /* 2..4 runs of 2 */
    APP_STAIRS_HOOK,          /* 3 then 1, once or twice */
    APP_STAIRS_KIND_COUNT,
} app_stairs_kind_t;

enum { APP_STAIRS_MAX_RUNS = 6, APP_STAIRS_LONGEST_RUN = 7 };

typedef struct {
    uint32_t random;                    /* xorshift32 state, never 0 */
    int32_t direction;                  /* direction of the last step */
    app_stairs_kind_t kind;             /* group being emitted */
    uint32_t groups;                    /* groups started so far */
    uint8_t runs[APP_STAIRS_MAX_RUNS];  /* run lengths of this group */
    uint8_t run_count;
    uint8_t run_index;
    uint8_t run_left;
} app_stairs_t;

uint32_t app_stairs_random(uint32_t *state);
/* The first group is always a straight run to the right. */
void app_stairs_init(app_stairs_t *stairs, uint32_t seed);
/* Direction (-1 or +1) of the next step; height only shifts the group mix. */
int32_t app_stairs_next(app_stairs_t *stairs, uint32_t height);
