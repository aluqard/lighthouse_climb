// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Turn the panel's scan so that the picture is upright with the board's right
 * edge (and the button module) pointing down. Call once after the Board is
 * created and before the first frame. False when the panel refuses. */
bool app_screen_turn_right_edge_down(void);

/** Turn a touch from the panel's own coordinates into those of the upright picture. */
void app_screen_turn_point(int32_t *x, int32_t *y);

/** Panel brightness, 1..100 percent. Call from the game loop between frames: it
 * waits (up to 0.2 s) until the last frame has left. False when not applied. */
bool app_screen_set_brightness(uint8_t percent);

#ifdef __cplusplus
}
#endif
