// SPDX-License-Identifier: Apache-2.0
#include "private/app_race.h"
#include <string.h>

uint32_t app_race_goal(uint8_t target)
{
    return (target + 1U) * APP_GAME_TARGET_STEPS;
}

static uint32_t offset(uint8_t target)
{
    return APP_GAME_TARGET_STEPS * target * (target + 1U) / 2;
}

const uint16_t *app_race_best(const app_race_t *race, uint8_t target)
{
    return race->best + offset(target);
}

static app_game_run_t measure(const uint16_t *step_ticks, uint32_t steps)
{
    app_game_run_t run = {.steps = steps};
    for (uint32_t i = 0; i < steps; ++i) {
        run.ticks += step_ticks[i];
    }
    return run;
}

void app_race_start(app_race_t *race, app_game_snapshot_t *state)
{
    const uint8_t target = state->settings.target;
    state->goal = app_race_goal(target);
    state->rival = state->records[target];
    race->climbed_at = 0;
    race->ghost_climbs_at = app_race_best(race, target)[0];
}

void app_race_climbed(app_race_t *race, const app_game_snapshot_t *state)
{
    const uint32_t ticks = state->race_ticks - race->climbed_at;
    race->current[state->score - 1] = (uint16_t)(ticks < UINT16_MAX ? ticks : UINT16_MAX);
    race->climbed_at = state->race_ticks;
}

void app_race_tick(app_race_t *race, app_game_snapshot_t *state)
{
    const uint16_t *ghost = app_race_best(race, state->settings.target);
    while (state->ghost_step < state->rival.steps && race->ghost_climbs_at <= state->race_ticks) {
        state->ghost_ticks = 0;
        if (++state->ghost_step < state->rival.steps) {
            race->ghost_climbs_at += ghost[state->ghost_step];
        }
    }
    ++state->ghost_ticks;
    ++state->race_ticks;
}

bool app_race_finish(app_race_t *race, app_game_snapshot_t *state)
{
    const uint8_t target = state->settings.target;
    const app_game_run_t run = measure(race->current, state->score), old = state->records[target];
    state->race_ticks = race->climbed_at;
    if (run.steps < old.steps || (run.steps == old.steps && run.ticks >= old.ticks)) {
        return false;
    }
    memcpy(race->best + offset(target), race->current, run.steps * sizeof(race->current[0]));
    state->records[target] = run;
    return true;
}

bool app_race_load(app_race_t *race, app_game_snapshot_t *state, uint8_t target, const uint16_t *step_ticks,
                   uint32_t steps)
{
    if (!step_ticks || target >= APP_GAME_TARGET_COUNT || !steps || steps > app_race_goal(target)) {
        return false;
    }
    memcpy(race->best + offset(target), step_ticks, steps * sizeof(*step_ticks));
    state->records[target] = measure(step_ticks, steps);
    return true;
}
