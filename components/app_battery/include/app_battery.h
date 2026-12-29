// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool known;       /**< False until the gauge answered once. */
    bool charging;    /**< Current flows into the cell. */
    uint8_t percent;  /**< Charge left, 0..100. */
} app_battery_t;

/** Attach the fuel gauge and poll it from a low-priority task. Blocks while the
 * gauge is checked. Call once, before touch polling starts. False without a gauge. */
bool app_battery_start(void);
/** Latest reading; never blocks. */
app_battery_t app_battery_read(void);

#ifdef __cplusplus
}
#endif
