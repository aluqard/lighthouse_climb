# SPDX-License-Identifier: Apache-2.0
"""Bake name, description and icon of the IDEA list on the device into listing/device/.

Usage (workspace Python): python tools/art/listing_text.py
Does what `mosaico.py project package` does in its "generate" mode, without libraqm, which
has no Windows build here. That library is for scripts with joined or reordered letters; for
Chinese and English one glyph per character, side by side, is the same text.
`mosaico.py project package` still checks the result.
"""
import sys
import tempfile
from pathlib import Path

import freetype
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT.parents[1] / "submodule/esp-mosaico-utils"))
from shared.ideas import font as ideas_font, presentation  # noqa: E402

SOURCE = ROOT / "tools/art/fonts/sc/NotoSansSC-VF.ttf"
WEIGHT = 500
TEXTS = {
    "en": ("Lighthouse Climb",
           "Climb a lighthouse with two buttons while the sea rises behind you. "
           "Three modes, four languages. Works by touch, too."),
    "zh-CN": ("灯塔攀登",
              "用两个按键攀登灯塔，海水正在身后上涨。三种模式，四种语言。没有按键模块也能触控游玩。"),
}


class PlainFont(ideas_font.Font):
    """Left-to-right text, one glyph per character."""

    def __init__(self, path, pixels, locale):
        self.face = freetype.Face(str(path))
        self.face.set_pixel_sizes(0, pixels)
        self.pixels, self.locale, self.bitmaps = pixels, locale, {}
        self.line_height = (self.face.size.height + 63) // 64
        self.ascender = (self.face.size.ascender + 63) // 64

    def shape(self, text, direction=0):
        glyphs, x, cluster = [], 0, 0
        for character in text:
            index = self.face.get_char_index(character)
            if not index:
                raise ValueError(f"The font does not cover {character}")
            glyphs.append((index, x, 0, cluster))
            x += self.bitmap(index)[4]
            cluster += len(character.encode())
        return glyphs, 0, x


def main():
    presentation.Font = PlainFont
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        path = Path(folder) / "font.ttf"
        instancer.instantiateVariableFont(TTFont(SOURCE), {"wght": WEIGHT}).save(path)
        for locale, (name, about) in TEXTS.items():
            files = presentation.generate_resources(name=name, description=about, locale=locale,
                                                    font=path, icon=ROOT / "listing/icon.png")
            target = ROOT / "listing/device" / locale
            target.mkdir(parents=True, exist_ok=True)
            for file, data in files.items():
                (target / file).write_bytes(data)
            print(locale, {file: len(data) for file, data in files.items()})


if __name__ == "__main__":
    main()
