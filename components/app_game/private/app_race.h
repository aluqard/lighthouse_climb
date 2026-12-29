// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "../include/app_game.h"

/* Clock, records and ghost of the challenge mode. A run is stored as the ticks
 * before each climb, so replaying it needs no knowledge of the stairs. */
enum {
    APP_RACE_LONGEST = APP_GAME_TARGET_COUNT * APP_GAME_TARGET_STEPS,
    APP_RACE_POOL = APP_GAME_TARGET_STEPS * APP_GAME_TARGET_COUNT * (APP_GAME_TARGET_COUNT + 1) / 2,
};

typedef struct {
    uint16_t best[APP_RACE_POOL];         /* the best run of every goal, one after another */
    uint16_t current[APP_RACE_LONGEST];
    uint32_t climbed_at;                  /* clock at the last climb */
    uint32_t ghost_climbs_at;             /* clock at the ghost's next climb */
} app_race_t;

uint32_t app_race_goal(uint8_t target);
/* Prepare the state for a race to the chosen goal. */
void app_race_start(app_race_t *race, app_game_snapshot_t *state);
/* Note the climb that led to state->score. */
void app_race_climbed(app_race_t *race, const app_game_snapshot_t *state);
/* Move the ghost, then the clock. */
void app_race_tick(app_race_t *race, app_game_snapshot_t *state);
/* Stop the clock at the last climb and keep the run if it is the best. */
bool app_race_finish(app_race_t *race, app_game_snapshot_t *state);
bool app_race_load(app_race_t *race, app_game_snapshot_t *state, uint8_t target, const uint16_t *step_ticks,
                   uint32_t steps);
const uint16_t *app_race_best(const app_race_t *race, uint8_t target);
