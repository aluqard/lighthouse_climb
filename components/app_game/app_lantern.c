// SPDX-License-Identifier: Apache-2.0
#include "private/app_lantern.h"
#include "include/app_game.h"

enum { CANDLE_MIN_STEPS = 36, CANDLE_MAX_STEPS = 44 };

static const struct {
    float tide_speed;
    float burn_seconds;
} STAGES[APP_GAME_STAGES] = {{1.5f, 24}, {2.1f, 17}, {2.8f, 13}, {3.5f, 10.5f}, {4.2f, 9}};

uint32_t app_lantern_stage(uint32_t step)
{
    const uint32_t stage = step / APP_GAME_BEACON_STEPS + 1;
    return stage < APP_GAME_STAGES ? stage : APP_GAME_STAGES;
}

float app_lantern_tide_speed(uint32_t stage)
{
    return STAGES[stage - 1].tide_speed;
}

float app_lantern_burn_seconds(uint32_t stage)
{
    return STAGES[stage - 1].burn_seconds;
}

uint32_t app_lantern_next_candle(uint32_t step, uint32_t ticket)
{
    const uint32_t candle = step + CANDLE_MIN_STEPS + ticket % (CANDLE_MAX_STEPS - CANDLE_MIN_STEPS + 1);
    return candle % APP_GAME_BEACON_STEPS ? candle : candle - 1;
}
