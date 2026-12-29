// SPDX-License-Identifier: Apache-2.0
#include "private/app_gfx.h"
#include <math.h>
#include <stddef.h>

enum {
    SUBROWS = 4,      /* vertical samples per pixel row for shape edges */
    GLOW_LEVELS = 256,
};

static int32_t min_i(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static int32_t max_i(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

static float clamp_f(float value, float low, float high)
{
    return value < low ? low : (value > high ? high : value);
}

static uint16_t to_565(uint32_t color)
{
    return (uint16_t)((color >> 8 & 0xF800U) | (color >> 5 & 0x07E0U) | (color >> 3 & 0x001FU));
}

/* Blend with a 0..32 weight; both halves of the pixel in one multiplication. */
static inline uint16_t blend(uint16_t below, uint16_t above, uint32_t alpha)
{
    const uint32_t mask = 0x07E0F81FU;
    const uint32_t from = (below | (uint32_t)below << 16) & mask;
    const uint32_t to = (above | (uint32_t)above << 16) & mask;
    const uint32_t mixed = (from + (((to - from) * alpha) >> 5)) & mask;
    return (uint16_t)(mixed | mixed >> 16);
}

/* Like blend, but spreads the rounding by a threshold of 0..31 in every channel.
 * Plain blend rounds down, which tints wide, soft transitions. */
static inline uint16_t blend_dithered(uint16_t below, uint16_t above, uint32_t alpha, uint32_t threshold)
{
    const uint32_t mask = 0x07E0F81FU;
    const uint32_t from = (below | (uint32_t)below << 16) & mask;
    const uint32_t to = (above | (uint32_t)above << 16) & mask;
    const uint32_t spread = threshold * (1U | 1U << 11 | 1U << 21);
    const uint32_t mixed = ((from * (32U - alpha) + to * alpha + spread) >> 5) & mask;
    return (uint16_t)(mixed | mixed >> 16);
}

/* 4x4 ordered dither, 0..15; hides RGB565 banding in gradients. */
static inline uint32_t dither(int32_t x, int32_t y)
{
    static const uint8_t PATTERN[4][4] = {
        {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}
    };
    return PATTERN[y & 3][x & 3];
}

/* 8-bit channels to RGB565, rounding by the dither value. */
static inline uint16_t pack_dithered(uint32_t r, uint32_t g, uint32_t b, uint32_t threshold)
{
    r += threshold >> 1;
    g += threshold >> 2;
    b += threshold >> 1;
    return (uint16_t)((r > 255 ? 31 : r >> 3) << 11 | (g > 255 ? 63 : g >> 2) << 5 | (b > 255 ? 31 : b >> 3));
}

uint32_t app_gfx_mix(uint32_t from, uint32_t to, float amount)
{
    const uint32_t weight = (uint32_t)(clamp_f(amount, 0, 1) * 256.0f + 0.5f);
    uint32_t mixed = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const uint32_t a = from >> shift & 0xFFU, b = to >> shift & 0xFFU;
        mixed |= (a * (256U - weight) + b * weight) >> 8 << shift;
    }
    return mixed;
}

uint16_t app_gfx_dithered(uint32_t color, int32_t x, int32_t y)
{
    return pack_dithered(color >> 16, color >> 8 & 0xFFU, color & 0xFFU, dither(x, y));
}

void app_gfx_gradient(const app_gfx_t *gfx, int32_t y, int32_t height, uint32_t top, uint32_t bottom)
{
    if (height <= 0) {
        return;
    }
    const int32_t end = min_i(y + height, gfx->clip_bottom);
    for (int32_t row = max_i(y, gfx->clip_top); row < end; ++row) {
        const uint32_t color = app_gfx_mix(top, bottom, (float)(row - y) / (float)height);
        uint16_t cells[4];
        for (int32_t x = 0; x < 4; ++x) {
            cells[x] = app_gfx_dithered(color, x, row);
        }
        uint16_t *line = gfx->pixels + row * gfx->stride;
        for (int32_t x = 0; x < gfx->width; ++x) {
            line[x] = cells[x & 3];
        }
    }
}

/* One pixel row of a convex shape, given its horizontal extent on each subrow. */
static void fill_extents(const app_gfx_t *gfx, int32_t row, const float *left, const float *right,
                         uint16_t color, uint32_t alpha)
{
    float outer_left = (float)gfx->width, outer_right = 0;
    float inner_left = 0, inner_right = (float)gfx->width;
    for (int i = 0; i < SUBROWS; ++i) {
        if (left[i] < right[i]) {
            outer_left = fminf(outer_left, left[i]);
            outer_right = fmaxf(outer_right, right[i]);
        }
        inner_left = fmaxf(inner_left, left[i]);
        inner_right = fminf(inner_right, right[i]);
    }
    const int32_t first = max_i(0, (int32_t)floorf(outer_left));
    const int32_t last = min_i(gfx->width, (int32_t)ceilf(outer_right));
    uint16_t *line = gfx->pixels + row * gfx->stride;
    for (int32_t x = first; x < last; ++x) {
        if ((float)x >= inner_left && (float)(x + 1) <= inner_right) {
            line[x] = alpha >= APP_GFX_OPAQUE ? color : blend(line[x], color, alpha);
            continue;
        }
        float covered = 0;
        for (int i = 0; i < SUBROWS; ++i) {
            covered += fmaxf(0, fminf(right[i], (float)(x + 1)) - fmaxf(left[i], (float)x));
        }
        line[x] = blend(line[x], color, (uint32_t)(covered / SUBROWS * (float)alpha + 0.5f));
    }
}

void app_gfx_rounded(const app_gfx_t *gfx, float x, float y, float width, float height, float radius,
                     uint32_t color, uint32_t alpha)
{
    if (width <= 0 || height <= 0 || !alpha) {
        return;
    }
    radius = clamp_f(radius, 0, fminf(width, height) / 2);
    const uint16_t packed = to_565(color);
    const int32_t end = min_i(gfx->clip_bottom, (int32_t)ceilf(y + height));
    for (int32_t row = max_i(gfx->clip_top, (int32_t)floorf(y)); row < end; ++row) {
        float left[SUBROWS], right[SUBROWS];
        for (int i = 0; i < SUBROWS; ++i) {
            const float line = (float)row + ((float)i + 0.5f) / SUBROWS;
            left[i] = right[i] = x;
            if (line < y || line > y + height) {
                continue; /* empty extent */
            }
            const float depth = fminf(line - y, y + height - line);
            const float rise = fmaxf(0, radius - depth);
            const float inset = radius - sqrtf(fmaxf(0, radius * radius - rise * rise));
            left[i] = x + inset;
            right[i] = x + width - inset;
        }
        fill_extents(gfx, row, left, right, packed, alpha);
    }
}

void app_gfx_circle(const app_gfx_t *gfx, float x, float y, float radius, uint32_t color, uint32_t alpha)
{
    app_gfx_rounded(gfx, x - radius, y - radius, 2 * radius, 2 * radius, radius, color, alpha);
}

void app_gfx_terrain(const app_gfx_t *gfx, const float *top, int32_t bottom, uint32_t color)
{
    float highest = top[0], lowest = top[0];
    for (int32_t x = 1; x < gfx->width; ++x) {
        highest = fminf(highest, top[x]);
        lowest = fmaxf(lowest, top[x]);
    }
    const uint16_t packed = to_565(color);
    const int32_t end = min_i(bottom, gfx->clip_bottom);
    const float solid = ceilf(lowest);
    for (int32_t row = max_i(gfx->clip_top, (int32_t)floorf(highest)); row < end; ++row) {
        uint16_t *line = gfx->pixels + row * gfx->stride;
        if ((float)row >= solid) {
            for (int32_t x = 0; x < gfx->width; ++x) {
                line[x] = packed;
            }
            continue;
        }
        for (int32_t x = 0; x < gfx->width; ++x) {
            const float covered = (float)(row + 1) - top[x];
            if (covered >= 1) {
                line[x] = packed;
            } else if (covered > 0) {
                line[x] = blend(line[x], packed, (uint32_t)(covered * APP_GFX_OPAQUE));
            }
        }
    }
}

void app_gfx_glow(const app_gfx_t *gfx, float x, float y, float radius, uint32_t color, float strength)
{
    if (radius < 1 || strength <= 0) {
        return;
    }
    /* Integer math per pixel: light fades with the cube of the remaining squared
     * distance, which gives a bright core and a long soft tail. The dither
     * decides between two neighbouring blend weights. */
    const int32_t center_x = (int32_t)lroundf(x), center_y = (int32_t)lroundf(y);
    const int32_t reach = (int32_t)radius;
    const int32_t scale = (int32_t)(GLOW_LEVELS * 65536.0f / (radius * radius));
    const int32_t peak = (int32_t)(256.0f * clamp_f(strength, 0, 1));
    const uint16_t light = to_565(color);
    const int32_t end = min_i(gfx->clip_bottom, center_y + reach);
    for (int32_t row = max_i(gfx->clip_top, center_y - reach); row < end; ++row) {
        const int32_t dy = row - center_y;
        const int32_t half = (int32_t)sqrtf((float)(reach * reach - dy * dy));
        const int32_t last = min_i(gfx->width, center_x + half);
        uint16_t *line = gfx->pixels + row * gfx->stride;
        for (int32_t column = max_i(0, center_x - half); column < last; ++column) {
            const int32_t dx = column - center_x;
            const int32_t rest = GLOW_LEVELS - ((dx * dx + dy * dy) * scale >> 16);
            if (rest <= 0) {
                continue;
            }
            const int32_t weight = (rest * rest * rest >> 16) * peak >> 8;
            const uint32_t alpha = ((uint32_t)weight * 2 + dither(column, row)) >> 4;
            if (alpha) {
                /* Another cell of the pattern, so the two roundings do not add up. */
                line[column] = blend_dithered(line[column], light, alpha, dither(row + 1, column + 2) * 2 + 1);
            }
        }
    }
}

void app_gfx_sprite(const app_gfx_t *gfx, art_sprite_id_t id, float x, float y, bool mirrored, uint32_t alpha)
{
    if (!alpha) {
        return;
    }
    const art_sprite_t *sprite = &ART_SPRITES[id];
    const int32_t anchor = (int32_t)lroundf(x);
    const int32_t start = mirrored ? anchor - sprite->left - sprite->width : anchor + sprite->left;
    const int32_t top = (int32_t)lroundf(y) + sprite->top;
    const int32_t first = max_i(0, -start), last = min_i(sprite->width, gfx->width - start);
    const int32_t end = min_i(sprite->height, gfx->clip_bottom - top);
    for (int32_t row = max_i(0, gfx->clip_top - top); row < end; ++row) {
        const uint8_t *source = sprite->pixels + row * sprite->width;
        uint16_t *line = gfx->pixels + (top + row) * gfx->stride + start;
        for (int32_t column = first; column < last; ++column) {
            const uint8_t index = source[mirrored ? sprite->width - 1 - column : column];
            const uint32_t weight = sprite->alphas[index] * alpha / APP_GFX_OPAQUE;
            if (weight >= APP_GFX_OPAQUE) {
                line[column] = sprite->colors[index];
            } else if (weight) {
                line[column] = blend(line[column], sprite->colors[index], weight);
            }
        }
    }
}

/* Next code point of a valid UTF-8 string of up to three bytes; 0 at the end. */
static uint32_t next_codepoint(const char **cursor)
{
    const uint8_t *bytes = (const uint8_t *)*cursor;
    uint32_t value = *bytes;
    int extra = 0;
    if (!value) {
        return 0;
    }
    if (value >= 0xE0) {
        value &= 0x0F;
        extra = 2;
    } else if (value >= 0xC0) {
        value &= 0x1F;
        extra = 1;
    }
    ++bytes;
    for (; extra > 0 && *bytes; --extra) {
        value = value << 6 | (*bytes++ & 0x3FU);
    }
    *cursor = (const char *)bytes;
    return value;
}

static const art_glyph_t *find_glyph(const art_font_t *font, uint32_t codepoint)
{
    int32_t low = 0, high = font->glyph_count - 1;
    while (low <= high) {
        const int32_t middle = (low + high) / 2;
        const art_glyph_t *glyph = &font->glyphs[middle];
        if (glyph->codepoint == codepoint) {
            return glyph;
        }
        if (glyph->codepoint < codepoint) {
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }
    return NULL;
}

int32_t app_gfx_text_width(const app_gfx_t *gfx, art_font_id_t font, const char *utf8)
{
    int32_t width = 0;
    for (uint32_t codepoint; (codepoint = next_codepoint(&utf8)) != 0;) {
        const art_glyph_t *glyph = find_glyph(&ART_FONTS[gfx->language][font], codepoint);
        width += glyph ? glyph->advance : 0;
    }
    return width;
}

static void draw_glyph(const app_gfx_t *gfx, const art_font_t *font, const art_glyph_t *glyph,
                       int32_t pen, int32_t baseline, uint16_t color, uint32_t alpha)
{
    const uint8_t *mask = font->masks + glyph->offset;
    const int32_t left = pen + glyph->left, top = baseline + glyph->top;
    const int32_t first = max_i(0, -left), last = min_i(glyph->width, gfx->width - left);
    const int32_t end = min_i(glyph->height, gfx->clip_bottom - top);
    for (int32_t row = max_i(0, gfx->clip_top - top); row < end; ++row) {
        uint16_t *line = gfx->pixels + (top + row) * gfx->stride + left;
        for (int32_t column = first; column < last; ++column) {
            const int32_t position = row * glyph->width + column;
            const uint32_t value = position & 1 ? mask[position >> 1] >> 4 : mask[position >> 1] & 15U;
            if (value) {
                line[column] = blend(line[column], color, value * alpha / 15U);
            }
        }
    }
}

void app_gfx_text(const app_gfx_t *gfx, art_font_id_t id, const char *utf8, float x, float y,
                  app_gfx_align_t align, uint32_t color, uint32_t alpha)
{
    const art_font_t *font = &ART_FONTS[gfx->language][id];
    int32_t pen = (int32_t)lroundf(x);
    if (align != APP_GFX_LEFT) {
        const int32_t width = app_gfx_text_width(gfx, id, utf8);
        pen -= align == APP_GFX_CENTER ? width / 2 : width;
    }
    const int32_t baseline = (int32_t)lroundf(y) + font->digit_height / 2;
    for (uint32_t codepoint; (codepoint = next_codepoint(&utf8)) != 0;) {
        const art_glyph_t *glyph = find_glyph(font, codepoint);
        if (glyph) {
            draw_glyph(gfx, font, glyph, pen, baseline, to_565(color), alpha);
            pen += glyph->advance;
        }
    }
}
