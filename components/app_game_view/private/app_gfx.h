// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "art_data.h"

/* Anti-aliased drawing into an RGB565 surface. The Engine's raylib shapes have
 * hard edges, so this small set covers what the game needs. Colors are
 * 0xRRGGBB, alpha is 0..APP_GFX_OPAQUE. Everything is clipped to rows
 * [clip_top, clip_bottom) and to the surface width. */
enum { APP_GFX_OPAQUE = 32, APP_GFX_MAX_WIDTH = 480 };

typedef struct {
    uint16_t *pixels;
    int32_t stride;  /* pixels per row */
    int32_t width;   /* at most APP_GFX_MAX_WIDTH */
    int32_t clip_top;
    int32_t clip_bottom;
    art_language_t language;  /* of the text drawn here */
} app_gfx_t;

typedef enum {
    APP_GFX_LEFT = 0,
    APP_GFX_CENTER,
    APP_GFX_RIGHT,
} app_gfx_align_t;

uint32_t app_gfx_mix(uint32_t from, uint32_t to, float amount);
/* A color as RGB565 with the 4 x 4 ordered dither of this pixel. */
uint16_t app_gfx_dithered(uint32_t color, int32_t x, int32_t y);

/* Dithered vertical gradient over the whole width; colors apply at y and y + height. */
void app_gfx_gradient(const app_gfx_t *gfx, int32_t y, int32_t height, uint32_t top, uint32_t bottom);
void app_gfx_circle(const app_gfx_t *gfx, float x, float y, float radius, uint32_t color, uint32_t alpha);
void app_gfx_rounded(const app_gfx_t *gfx, float x, float y, float width, float height, float radius,
                     uint32_t color, uint32_t alpha);
/* Fill every column from top[x] down to the row `bottom`. top has `width` entries. */
void app_gfx_terrain(const app_gfx_t *gfx, const float *top, int32_t bottom, uint32_t color);
/* Soft light: strength 0..1 at the centre, zero at the radius. */
void app_gfx_glow(const app_gfx_t *gfx, float x, float y, float radius, uint32_t color, float strength);
void app_gfx_sprite(const app_gfx_t *gfx, art_sprite_id_t id, float x, float y, bool mirrored, uint32_t alpha);
/* y is the vertical centre of the digits. Unknown characters are skipped. */
void app_gfx_text(const app_gfx_t *gfx, art_font_id_t font, const char *utf8, float x, float y,
                  app_gfx_align_t align, uint32_t color, uint32_t alpha);
int32_t app_gfx_text_width(const app_gfx_t *gfx, art_font_id_t font, const char *utf8);
