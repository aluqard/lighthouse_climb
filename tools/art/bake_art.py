# SPDX-License-Identifier: Apache-2.0
"""Bake the game's sprites and glyphs into C tables shared by Host and device.

Usage: python tools/art/bake_art.py [--kr FILE] [--sc FILE] [--jp FILE]
Needs Pillow and fontTools. All shapes are drawn here from scratch; the fonts are the
variable Noto Sans KR, SC and JP (SIL Open Font License 1.1) from
https://github.com/google/fonts, ofl/notosanskr, ofl/notosanssc and ofl/notosansjp. They are
not part of the project: put the last two into tools/art/fonts/ under the names below.
Characters come from private/app_texts.h. Output: components/app_game_view/art_data.c
"""
import argparse
import math
import re
from pathlib import Path

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "components/app_game_view/art_data.c"
TEXTS = ROOT / "components/app_game_view/private/app_texts.h"
SCALE = 8  # supersampling
FLAME = "#FFC247"
INK = "#0A0F2B"
SHELL = "#20306E"

# (side, top, lip) per palette; keep the order of the palettes in app_scene.c.
STEP_COLORS = [
    ("#A8476B", "#F28FA2", "#FFC4C6"),
    ("#8C6A34", "#E9C46A", "#FFEDB3"),
    ("#2F7F78", "#8FE0B4", "#D4FFE2"),
    ("#3F5BA6", "#8DBDF2", "#DCEEFF"),
]

DIGITS = "0123456789"
# name: (pixel size, weight, characters besides those in app_texts.h)
FONTS = {
    "title": (60, 900, ""),
    "giant": (96, 900, DIGITS),
    "score": (54, 900, DIGITS + ":."),
    "head": (29, 800, DIGITS + "+-"),
    "item": (22, 800, DIGITS),
    "label": (19, 800, DIGITS + ":.%"),
    "body": (17, 600, DIGITS),
}
# Pixel sizes that differ in one language; the English title is much longer.
SIZES = {("title", "english"): 44}
# The order of art_language_t. The same character differs between the last two.
LANGUAGES = ("korean", "english", "chinese", "japanese")


def rgb(value):
    return tuple(int(value[i:i + 2], 16) for i in (1, 3, 5))


def mix(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(rgb(a), rgb(b)))


class Sprite:
    """Supersampled RGBA canvas; (0, 0) is the sprite's anchor."""

    def __init__(self, left, top, right, bottom):
        self.left, self.top = left, top
        self.size = (right - left, bottom - top)
        self.image = Image.new("RGBA", (self.size[0] * SCALE, self.size[1] * SCALE))
        self.draw = ImageDraw.Draw(self.image)

    def point(self, x, y):
        return ((x - self.left) * SCALE, (y - self.top) * SCALE)

    def poly(self, points, fill):
        self.draw.polygon([self.point(x, y) for x, y in points], fill=fill)

    def rect(self, x, y, w, h, fill, radius=0):
        self.draw.rounded_rectangle([self.point(x, y), self.point(x + w, y + h)], radius * SCALE, fill=fill)

    def circle(self, x, y, r, fill):
        self.draw.ellipse([self.point(x - r, y - r), self.point(x + r, y + r)], fill=fill)

    def line(self, a, b, width, fill):
        self.draw.line([self.point(*a), self.point(*b)], fill=fill, width=round(width * SCALE))

    def finish(self):
        return self.left, self.top, self.image.resize(self.size, Image.LANCZOS)


def step(colors, lit):
    side, top, lip = colors
    s = Sprite(-31, -6, 31, 28)
    fan = [(-26, 4)] + [(math.cos(math.pi - math.pi * i / 24) * 27, 6 + math.sin(math.pi * i / 24) * 19)
                        for i in range(25)] + [(26, 4)]
    s.poly(fan, side)
    for i in range(1, 6):
        a = math.pi - math.pi * i / 6
        s.line((0, 4), (math.cos(a) * 24.5, 5 + math.sin(a) * 17), 2, mix(side, top, .45))
    s.rect(-29, -4, 58, 10, FLAME if lit else top, 5)
    s.rect(-25, -4, 50, 3, "#FFF0C0" if lit else lip, 1.5)
    return s.finish()


def buoy(lit):
    """Beacon on every 50th step; the anchor is the step surface."""
    s = Sprite(-14, -74, 14, 1)
    s.rect(-2.5, -42, 5, 42, "#F4E9D8")
    s.poly([(-11, -42), (11, -42), (7, -60), (-7, -60)], FLAME if lit else "#4A5480")
    if lit:
        s.poly([(-5, -44), (5, -44), (3, -57), (-3, -57)], "#FFF3C9")
    s.poly([(-12, -60), (12, -60), (0, -71)], "#E5484D")
    return s.finish()


def wick(k, lit):
    """Hermit crab with a lantern for a shell, facing right; the anchor is between its feet."""
    s = Sprite(math.floor(-23 * k), math.floor(-61 * k), math.ceil(34 * k), 2)

    def p(x, y):
        return x * k, -y * k

    body, dark = "#E5533D", "#A93228"
    for x in (-11, -3, 6):
        s.poly([p(x, 9), p(x + 4, 9), p(x + 3, 0), p(x - 1, 0)], dark)
    s.poly([p(-15, 8), p(16, 8), p(20, 15), p(12, 21), p(-15, 17)], body)
    s.poly([p(-20, 15), p(9, 15), p(6, 42), p(-17, 42)], SHELL)
    s.poly([p(-16, 18), p(5, 18), p(3, 39), p(-14, 39)], FLAME if lit else "#4A5480")
    if lit:
        s.poly([p(-10, 19), p(-1, 19), p(1, 26), p(-5, 37), p(-11, 26)], "#FFF3C9")
    s.poly([p(-21, 42), p(10, 42), p(-5, 55)], SHELL)
    s.circle(*p(-5, 57), 3 * k, SHELL)
    for x, y in ((12, 27), (18, 24)):
        s.line(p(x - 1, 17), p(x, y), 3 * k, body)
        s.circle(*p(x, y + 2), 4.2 * k, "#FFFFFF")
        s.circle(*p(x + 1.3, y + 2), 2.1 * k, INK)
    s.circle(*p(23, 11), 6.5 * k, body)
    s.poly([p(23, 12), p(32, 17), p(31, 9)], "#2C3F86")
    return s.finish()


def key_icon(turn):
    """Icon inside the round button hint, 17 px radius around the anchor."""
    s = Sprite(-13, -13, 13, 13)
    if turn:
        s.draw.arc([s.point(-8, -8), s.point(8, 8)], 200, 90, fill=INK, width=3 * SCALE)
        s.poly([(-12, -1), (-3, -3), (-9, -10)], INK)
    else:
        s.poly([(-9, 3), (9, 3), (0, -9)], INK)
        s.rect(-9, 5, 18, 3, INK)
    return s.finish()


def key_settings():
    s = Sprite(-13, -13, 13, 13)
    for i in range(8):
        s.circle(8.5 * math.cos(i * math.pi / 4), 8.5 * math.sin(i * math.pi / 4), 2.8, INK)
    s.circle(0, 0, 8, INK)
    s.circle(0, 0, 3.4, (0, 0, 0, 0))
    return s.finish()


def key_next():
    s = Sprite(-13, -13, 13, 13)
    s.poly([(-8, -6), (8, -6), (0, 6)], INK)
    return s.finish()


def key_change():
    s = Sprite(-13, -13, 13, 13)
    s.rect(-8, -1.8, 16, 3.6, INK, 1.5)
    s.rect(-1.8, -8, 3.6, 16, INK, 1.5)
    return s.finish()


def bolt():
    """Charging sign beside the battery."""
    s = Sprite(-8, -11, 8, 11)
    s.poly([(2, -10), (-7, 2), (-1, 2), (-4, 10), (6, -3), (0, -3)], FLAME)
    return s.finish()


def heart(full):
    s = Sprite(-13, -12, 13, 13)
    for grow, color in ((1.6, INK), (0, "#FF6B6B" if full else "#34427F")):
        s.circle(-4.7, -3.5, 5.6 + grow, color)
        s.circle(4.7, -3.5, 5.6 + grow, color)
        s.poly([(-9.6 - grow, -.6), (9.6 + grow, -.6), (0, 10 + grow * 1.3)], color)
    if full:
        s.circle(-5.2, -4.8, 1.8, "#FFD0CC")
    return s.finish()


def candle():
    """Pickup of the lantern mode; the anchor is the step surface."""
    s = Sprite(-14, -46, 14, 2)
    s.rect(-11, -4, 22, 4, "#C98A2B", 2)
    s.rect(-6, -24, 12, 21, "#FFF3DC", 2.5)
    s.rect(2, -23, 4, 19, "#E8D3AE", 2)
    s.poly([(-6, -22), (-6, -14), (-3.4, -14), (-2.6, -20)], "#FFFFFF")
    s.line((0, -24), (0, -28), 1.4, INK)
    s.circle(0, -30, 5, "#FF9A3C")
    s.poly([(-4.8, -31), (4.8, -31), (0, -44)], "#FF9A3C")
    s.circle(0, -29.4, 3, "#FFF3C9")
    s.poly([(-2.8, -30), (2.8, -30), (0, -38)], "#FFF3C9")
    return s.finish()


def moon():
    s = Sprite(-35, -35, 35, 35)
    s.circle(0, 0, 34, "#FFFFFF")
    s.circle(13, -8, 29, (0, 0, 0, 0))
    return s.finish()


def array(name, kind, values, per_line=32):
    lines = [f"static const {kind} {name}[] = {{"]
    for i in range(0, len(values), per_line):
        lines.append("    " + ",".join(map(str, values[i:i + per_line])) + ",")
    lines.append("};")
    return lines


def emit_sprite(name, sprite):
    left, top, image = sprite
    indexed = image.quantize(255, Image.Quantize.FASTOCTREE)
    table = indexed.getpalette("RGBA")
    pixels = list(indexed.tobytes())
    colors, alphas = [], []
    for i in range(len(table) // 4):
        r, g, b, a = table[4 * i:4 * i + 4]
        colors.append((r >> 3) << 11 | (g >> 2) << 5 | b >> 3)
        alphas.append(round(a * 32 / 255))
    out = array(f"{name}_pixels", "uint8_t", pixels, 64)
    out += array(f"{name}_colors", "uint16_t", colors)
    out += array(f"{name}_alphas", "uint8_t", alphas)
    entry = (f"{{{image.width}, {image.height}, {left}, {top}, "
             f"{name}_pixels, {name}_colors, {name}_alphas}}")
    return out, entry, len(pixels)


def read_texts():
    """Characters per (font, language number) in app_texts.h, without the places for values."""
    found = {}
    entry = r'APP_TEXT\(\w+, ART_FONT_(\w+),((?:\s*"[^"]*"[,)]){4})'
    source = TEXTS.read_text(encoding="utf-8")
    entries = re.findall(entry, source)
    if len(entries) != len(re.findall(r"^APP_TEXT", source, re.MULTILINE)):
        raise SystemExit(f"{TEXTS.name}: every text needs a font and {len(LANGUAGES)} languages")
    for font, words in entries:
        for i, text in enumerate(re.findall(r'"([^"]*)"', words)):
            key = (font.lower(), i)
            found[key] = found.get(key, "") + re.sub(r"%lu|%s", "", text)
    return found


def require(path, characters):
    known = TTFont(path, lazy=True).getBestCmap()
    missing = [character for character in sorted(set(characters)) if ord(character) not in known]
    if missing:
        raise SystemExit(f"{path} lacks {''.join(missing)}")


def emit_font(name, path, size, weight, characters):
    font = ImageFont.truetype(path, size)
    font.set_variation_by_axes([weight])
    masks, glyphs = [], []
    for character in sorted(set(characters)):
        box = font.getbbox(character, anchor="ls")
        width, height = max(0, box[2] - box[0]), max(0, box[3] - box[1])
        offset = len(masks)
        if width and height and character != " ":
            image = Image.new("L", (width, height))
            ImageDraw.Draw(image).text((-box[0], -box[1]), character, font=font, fill=255, anchor="ls")
            values = [round(v * 15 / 255) for v in image.tobytes()]
            if len(values) % 2:
                values.append(0)
            masks += [values[i] | values[i + 1] << 4 for i in range(0, len(values), 2)]
        else:
            width = height = 0
        glyphs.append(f"    {{{offset}, 0x{ord(character):04X}, {width}, {height}, "
                      f"{box[0]}, {box[1]}, {round(font.getlength(character))}}},")
    reference = font.getbbox("0", anchor="ls")
    out = array(f"font_{name}_masks", "uint8_t", masks, 64)
    out += [f"static const art_glyph_t font_{name}_glyphs[] = {{", *glyphs, "};"]
    entry = f"{{font_{name}_masks, font_{name}_glyphs, {len(glyphs)}, {-reference[1]}}}"
    return out, entry, len(masks)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--kr", default="C:/Windows/Fonts/NotoSansKR-VF.ttf")
    parser.add_argument("--sc", default=str(ROOT / "tools/art/fonts/sc/NotoSansSC-VF.ttf"))
    parser.add_argument("--jp", default=str(ROOT / "tools/art/fonts/jp/NotoSansJP-VF.ttf"))
    options = parser.parse_args()

    sprites = {}
    for i, colors in enumerate(STEP_COLORS):
        sprites[f"step_{i}"] = step(colors, False)
    for i, colors in enumerate(STEP_COLORS):
        sprites[f"step_lit_{i}"] = step(colors, True)
    sprites["buoy"] = buoy(False)
    sprites["buoy_lit"] = buoy(True)
    sprites["wick"] = wick(1.12, True)
    sprites["wick_dark"] = wick(1.12, False)
    sprites["wick_title"] = wick(2.5, True)
    sprites["wick_over"] = wick(1.6, False)
    sprites["key_turn"] = key_icon(True)
    sprites["key_climb"] = key_icon(False)
    sprites["key_settings"] = key_settings()
    sprites["key_next"] = key_next()
    sprites["key_change"] = key_change()
    sprites["bolt"] = bolt()
    sprites["moon"] = moon()
    sprites["heart"] = heart(True)
    sprites["heart_lost"] = heart(False)
    sprites["candle"] = candle()

    body, total = [], 0
    sprite_entries, font_entries = [], []
    for name, sprite in sprites.items():
        out, entry, size = emit_sprite(name, sprite)
        body += out
        total += size
        sprite_entries.append(f"    [ART_{name.upper()}] = {entry},")
    texts, baked = read_texts(), {}
    for i, language in enumerate(LANGUAGES):
        font_entries.append(f"    [ART_{language.upper()}] = {{")
        for name, (size, weight, extra) in FONTS.items():
            characters = "".join(sorted(set(extra + texts.get((name, i), ""))))
            # Latin letters and digits are the same in all three fonts.
            path = options.kr if characters.isascii() else (options.kr, options.kr, options.sc, options.jp)[i]
            size = SIZES.get((name, language), size)
            if (name, path, size, characters) not in baked:
                require(path, characters)
                out, entry, used = emit_font(f"{name}_{language}", path, size, weight, characters)
                body += out
                total += used
                baked[name, path, size, characters] = entry
            font_entries.append(f"        [ART_FONT_{name.upper()}] = {baked[name, path, size, characters]},")
        font_entries.append("    },")

    text = ["// SPDX-License-Identifier: Apache-2.0",
            "/* Generated by tools/art/bake_art.py; do not edit.",
            " * Glyphs: Noto Sans KR, SC and JP, SIL Open Font License 1.1. */",
            '#include "private/art_data.h"', "", *body, "",
            "const art_sprite_t ART_SPRITES[ART_SPRITE_COUNT] = {", *sprite_entries, "};", "",
            "const art_font_t ART_FONTS[ART_LANGUAGE_COUNT][ART_FONT_COUNT] = {", *font_entries, "};"]
    OUTPUT.write_text("\n".join(text) + "\n", encoding="utf-8", newline="\n")
    print(f"{OUTPUT.name}: {total} bytes of pixels, {len(sprites)} sprites, {len(baked)} fonts")


if __name__ == "__main__":
    main()
