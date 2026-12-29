// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { APP_STORE_DIFFICULTIES = 3 };

/** Values that survive a power cycle. The game checks their ranges. */
typedef struct {
    uint32_t best[APP_STORE_DIFFICULTIES];  /**< Steps, per difficulty: gentle, normal, rough. */
    uint32_t difficulty;                    /**< Index into best. */
    uint32_t volume;                        /**< 0 (off)..5. */
    uint32_t brightness;                    /**< 1..5. */
    uint32_t lantern_best;                  /**< Steps, lantern mode. */
    uint32_t mode;                          /**< Mode of the last game. */
    uint32_t target;                        /**< Chosen goal of the challenge mode. */
    uint32_t language;                      /**< 0 Korean, 1 English, 2 Chinese, 3 Japanese. */
} app_store_data_t;

/** Normal difficulty, full volume and brightness, Korean, no scores. */
#define APP_STORE_DEFAULTS {.best = {0}, .difficulty = 1, .volume = 5, .brightness = 5}

/** Fill APP_STORE_DEFAULTS, then stored values when readable. */
void app_store_load(app_store_data_t *out_data);
/** Write now; blocks for one flash write. False on failure. */
bool app_store_save(const app_store_data_t *data);
/** Best run of a challenge goal (0..4): the ticks before each climb. Stored apart
 * from the rest because of its size. Returns the steps read, 0 = none. */
uint32_t app_store_load_run(uint32_t target, uint16_t *out_step_ticks, uint32_t capacity);
/** Write now; blocks for one flash write. False on failure. */
bool app_store_save_run(uint32_t target, const uint16_t *step_ticks, uint32_t steps);
/** Seed for the stairs: random on the device, fixed in the simulator. */
uint32_t app_store_seed(void);

#ifdef __cplusplus
}
#endif
