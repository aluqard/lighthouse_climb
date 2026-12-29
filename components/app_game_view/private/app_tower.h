// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "app_gfx.h"

/* The lighthouse the stairs climb: painted bands, windows and one gallery per
 * floor. It fills columns [LEFT, LEFT + WIDTH) of every row, so nothing needs to
 * be drawn behind it there; only galleries reach LEDGE pixels further out. */
enum {
    APP_TOWER_LEFT = 78,
    APP_TOWER_WIDTH = 324,
    APP_TOWER_LEDGE = 18,
    APP_TOWER_BAND_HEIGHT = 340,
    APP_TOWER_FLOOR_HEIGHT = 1700,
};

typedef struct {
    uint16_t rows[2][4][APP_TOWER_WIDTH];  /* shaded pale and red rows, by dither row */
    uint32_t colors[2];
    uint32_t sky_top, sky_bottom;
} app_tower_t;

/* Prepare the colors for a sky; needed before the first draw. */
void app_tower_paint(app_tower_t *tower, uint32_t sky_top, uint32_t sky_bottom);
/* ground_y is the row of the tower's foot, usually far below the picture. The
 * front turns by `shift` pixels to the left. Unlit windows are dark. */
void app_tower_draw(const app_tower_t *tower, const app_gfx_t *gfx, float ground_y, float shift, bool lit);
