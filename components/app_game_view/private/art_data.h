// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

/* Tables written by tools/art/bake_art.py; keep the enum names in step with it. */
typedef enum {
    ART_STEP_0 = 0,  /* one plain step per palette */
    ART_STEP_1,
    ART_STEP_2,
    ART_STEP_3,
    ART_STEP_LIT_0,  /* one reached beacon step per palette */
    ART_STEP_LIT_1,
    ART_STEP_LIT_2,
    ART_STEP_LIT_3,
    ART_BUOY,
    ART_BUOY_LIT,
    ART_WICK,
    ART_WICK_DARK,
    ART_WICK_TITLE,
    ART_WICK_OVER,
    ART_KEY_TURN,
    ART_KEY_CLIMB,
    ART_KEY_SETTINGS,
    ART_KEY_NEXT,
    ART_KEY_CHANGE,
    ART_BOLT,
    ART_MOON,
    ART_HEART,
    ART_HEART_LOST,
    ART_CANDLE,
    ART_SPRITE_COUNT,
} art_sprite_id_t;

typedef enum {
    ART_FONT_TITLE = 0,
    ART_FONT_GIANT,
    ART_FONT_SCORE,
    ART_FONT_HEAD,
    ART_FONT_ITEM,
    ART_FONT_LABEL,
    ART_FONT_BODY,
    ART_FONT_COUNT,
} art_font_id_t;

/* Whose characters: the same one is written differently in Chinese and Japanese. */
typedef enum {
    ART_KOREAN = 0,
    ART_ENGLISH,
    ART_CHINESE,
    ART_JAPANESE,
    ART_LANGUAGE_COUNT,
} art_language_t;

typedef struct {
    int16_t width, height;   /* pixels */
    int16_t left, top;       /* top-left corner relative to the anchor */
    const uint8_t *pixels;   /* one table index per pixel */
    const uint16_t *colors;  /* RGB565 */
    const uint8_t *alphas;   /* 0..32 */
} art_sprite_t;

typedef struct {
    uint32_t offset;         /* byte offset of the 4-bit mask, low nibble first */
    uint16_t codepoint;
    uint8_t width, height;
    int8_t left, top;        /* relative to the pen on the baseline */
    uint8_t advance;
} art_glyph_t;

typedef struct {
    const uint8_t *masks;
    const art_glyph_t *glyphs;  /* sorted by codepoint */
    uint16_t glyph_count;
    uint8_t digit_height;       /* used to centre a line vertically */
} art_font_t;

extern const art_sprite_t ART_SPRITES[ART_SPRITE_COUNT];
extern const art_font_t ART_FONTS[ART_LANGUAGE_COUNT][ART_FONT_COUNT];
