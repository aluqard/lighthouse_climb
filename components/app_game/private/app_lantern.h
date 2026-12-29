// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

/* Numbers of the lantern mode. Stages are 1..APP_GAME_STAGES. */
uint32_t app_lantern_stage(uint32_t step);
/* Water speed, steps per second. */
float app_lantern_tide_speed(uint32_t stage);
/* Seconds a bright lantern burns. */
float app_lantern_burn_seconds(uint32_t stage);
/* Step of the candle after `step`; `ticket` is any random number. Never on a beacon. */
uint32_t app_lantern_next_candle(uint32_t step, uint32_t ticket);
