# SPDX-License-Identifier: Apache-2.0
"""Draw the pictures of the IDEA Center listing into listing/ from the game's own sprites.

Usage: python tools/art/listing_art.py SHOTS
SHOTS holds English 480x480 pictures of the game: classic, lantern, challenge, kelp, aurora,
dawn, night and touch, played without the module (.png). Fonts are the ones of bake_art.py.
"""
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

import bake_art as art

OUT = art.ROOT / "listing"
KR = "C:/Windows/Fonts/NotoSansKR-VF.ttf"
SC = str(art.ROOT / "tools/art/fonts/sc/NotoSansSC-VF.ttf")
W, H = 1600, 900
NIGHT = ("#0B1238", "#2C3F86", "#1B2A66", "#0E6E7C", "#0A5162", "#BFF3E6")  # harbour night
MINT = "#8FE0B4"  # the left button on the screen, as in the game
SHELL = "#EFEBE3"
AA = 2  # supersampling of the scenery


def font(path, size, weight):
    face = ImageFont.truetype(path, size)
    face.set_variation_by_axes([weight])
    return face


def gradient(size, top, bottom):
    strip = Image.new("RGB", (1, size[1]))
    for y in range(size[1]):
        strip.putpixel((0, y), art.mix(top, bottom, y / size[1]))
    return strip.resize(size)


def sprite(image, make, x, y, zoom):
    """Paste a game sprite `zoom` times its size with its anchor at (x, y)."""
    def finish(self):
        size = tuple(round(v * zoom) for v in self.size)
        return self.left, self.top, self.image.resize(size, Image.LANCZOS)
    keep, art.Sprite.finish = art.Sprite.finish, finish
    try:
        left, top, picture = make()
    finally:
        art.Sprite.finish = keep
    image.paste(picture, (round(x + left * zoom), round(y + top * zoom)), picture)


def glow(image, x, y, radius, color, strength):
    mask = Image.radial_gradient("L").point(lambda v: round(max(0, 1 - v / 181) ** 1.7 * 255 * strength))
    mask = mask.resize((2 * radius, 2 * radius), Image.BICUBIC)
    image.paste(Image.new("RGB", mask.size, color), (x - radius, y - radius), mask)


def hexed(color):
    return "#%02X%02X%02X" % tuple(color)


def tower(image, left, width, band, ground, crop):
    """The curved, banded wall of app_tower.c."""
    air = hexed(art.mix(NIGHT[0], NIGHT[1], .55))
    shade = hexed(art.mix(NIGHT[0], "#000000", .25))
    paints = [hexed(art.mix(air, "#F4E9D8", .30)), hexed(art.mix(air, "#D93A3A", .42))]
    radius, offset = width / 2, width * .105
    rows = []
    for paint in paints:
        row = Image.new("RGB", (width, 1))
        for x in range(width):
            side = (x + .5 - radius + offset) / (radius + offset)
            row.putpixel((x, 0), art.mix(shade, paint, .25 + .75 * math.sqrt(max(0, 1 - side * side))))
        rows.append(row)
    number, y = 0, ground
    while y > crop:
        image.paste(rows[number & 1].resize((width, band)), (left, y - band))
        number, y = number + 1, y - band
    return paints


def sea(image, level, height, colors, seed):
    """Two layers of narrow crests and wide troughs with foam on top."""
    big = Image.new("RGBA", (image.width * AA, image.height * AA))
    draw = ImageDraw.Draw(big)

    def line(x, lift, phase):
        a = math.sin(x / 210 + phase) * .5 + .5
        b = math.sin(x / 133 + phase * 1.7 + seed) * .5 + .5
        return level + lift - height * (.75 * a ** 2.4 + .3 * b)
    for lift, phase, color, foam in ((0, .4, colors[3], colors[5]), (70, 1.1, colors[4], None)):
        points = [(x * AA, line(x, lift, phase) * AA) for x in range(0, image.width + 4, 4)]
        draw.polygon([(0, big.height), *points, (big.width, big.height)], fill=color)
        if foam:
            draw.line(points, fill=foam, width=9 * AA, joint="curve")
    picture = big.resize(image.size, Image.LANCZOS)
    image.paste(picture, (0, 0), picture)


def sky(image, stars, seed, texts):
    """Night air with hills; no star shines through a box of `texts`."""
    draw = ImageDraw.Draw(image)
    dice = random.Random(seed)
    for _ in range(stars):
        x, y, r = dice.randrange(image.width), dice.randrange(round(image.height * .78)), dice.choice((1, 1.5, 2.2))
        shade = dice.uniform(.35, .9)
        if any(a <= x <= c and b <= y <= d for a, b, c, d in texts):
            continue
        draw.ellipse((x - r, y - r, x + r, y + r), fill=art.mix(NIGHT[1], "#FFFFFF", shade))
    for x, top, width in ((-60, 520, 330), (250, 610, 300), (1330, 480, 360)):
        x, top, width = (round(v * image.width / W) for v in (x, top, width))
        draw.polygon([(x, image.height), (x + width * .16, top + 60), (x + width * .5, top),
                      (x + width * .86, top + 90), (x + width, image.height)], fill=NIGHT[2])


def cover():
    image = gradient((W, H), NIGHT[0], NIGHT[1])
    sky(image, 110, 5, [(150, 210, 830, 650)])
    sprite(image, art.moon, 1445, 190, 1.7)
    left, width = 850, 520
    tower(image, left, width, 330, 960, -10)
    zoom = 3.0
    middle, foot = 1090, 560
    glow(image, middle - 8, foot - 120, 430, art.FLAME, .62)
    dx, dy = 31 * zoom * 1.05, 22 * zoom * 1.15
    # From the sea upwards; Wick stands on number 2.
    offsets = [(-2, 2), (-1, 1), (0, 0), (1, -1), (2, -2), (1, -3), (0, -4), (-1, -5), (0, -6), (1, -7), (2, -8)]
    for i, (x, y) in reversed(list(enumerate(offsets))):
        at = middle + x * dx * 1.05, foot + y * dy
        fade = i > 7
        layer = image.copy() if fade else image
        sprite(layer, lambda lit=i == 2: art.step(art.STEP_COLORS[0], lit), at[0], at[1] + 6, zoom)
        if fade:
            image.paste(Image.blend(image, layer, max(.25, 1 - (i - 7) * .3)))
    sprite(image, lambda: art.wick(2.0, True), middle, foot - 6, zoom)
    sea(image, 838, 66, NIGHT, 1.0)

    draw = ImageDraw.Draw(image)
    x = 164  # cards on the site cut 80 pixels off both sides
    for i, word in enumerate(("Lighthouse", "Climb")):
        draw.text((x - 5, 330 + i * 130), word, font=font(KR, 116, 900), fill="#FFFFFF", anchor="ls")
    draw.text((x, 556), "灯塔攀登", font=font(SC, 64, 800), fill=art.FLAME, anchor="ls")
    draw.text((x, 632), "The tide is rising. Keep the light alive.", font=font(KR, 34, 600), fill="#D6E2FF", anchor="ls")
    image.save(OUT / "cover.png", optimize=True)


def screen(shot, size, radius):
    """A picture of the game with the panel's rounded corners and a thin frame."""
    picture = Image.open(shot).convert("RGB").resize((size, size), Image.LANCZOS)
    big = Image.new("L", (size * 4, size * 4))
    ImageDraw.Draw(big).rounded_rectangle((0, 0, size * 4 - 1, size * 4 - 1), radius * 4, fill=255)
    return picture, big.resize((size, size), Image.LANCZOS)


def place(image, shot, x, y, size):
    radius, frame = round(size * 60 / 480), 12
    outer = Image.new("L", ((size + 2 * frame) * 4,) * 2)
    ImageDraw.Draw(outer).rounded_rectangle((0, 0, outer.width - 1, outer.height - 1), (radius + frame) * 4, fill=255)
    outer = outer.resize((size + 2 * frame,) * 2, Image.LANCZOS)
    shadow = Image.new("L", image.size)
    shadow.paste(outer, (x - frame, y - frame + 14))
    shadow = shadow.filter(ImageFilter.GaussianBlur(20)).point(lambda v: v // 2)
    image.paste(Image.new("RGB", image.size, "#050817"), (0, 0), shadow)
    image.paste(Image.new("RGB", outer.size, "#050817"), (x - frame, y - frame), outer)
    picture, mask = screen(shot, size, radius)
    image.paste(picture, (x, y), mask)


def modes(shots):
    image = gradient((W, H), NIGHT[0], NIGHT[1])
    sky(image, 70, 9, [(60, 600, 1540, 740)])
    sea(image, 836, 50, NIGHT, 2.2)
    draw = ImageDraw.Draw(image)
    size, gap = 450, 50
    start = (W - 3 * size - 2 * gap) // 2
    texts = (("classic", "Classic", "经典", "One wrong step ends it"),
             ("lantern", "Keep the Light", "守护灯火", "Three lives, a fading light"),
             ("challenge", "Challenge", "挑战", "Race your own ghost"))
    for i, (shot, name, chinese, about) in enumerate(texts):
        x = start + i * (size + gap)
        place(image, shots / f"{shot}.png", x, 118, size)
        head, small = font(KR, 42, 800), font(SC, 34, 700)
        wide = draw.textlength(name, head) + 16 + draw.textlength(chinese, small)
        at = x + (size - wide) / 2
        draw.text((at, 668), name, font=head, fill="#FFFFFF", anchor="ls")
        draw.text((at + wide, 668), chinese, font=small, fill=art.FLAME, anchor="rs")
        draw.text((x + size / 2, 720), about, font=font(KR, 28, 600), fill="#D6E2FF", anchor="ms")
    image.save(OUT / "modes.png", optimize=True)


def places(shots):
    image = gradient((W, H), NIGHT[0], NIGHT[1])
    sky(image, 60, 3, [(70, 310, 600, 560)])
    size, gap = 390, 24
    left = (W - 2 * size - gap) // 2 + 330
    for i, shot in enumerate(("night", "kelp", "aurora", "dawn")):
        place(image, shots / f"{shot}.png", left + i % 2 * (size + gap + 12), 36 + i // 2 * (size + gap + 12), size)
    draw = ImageDraw.Draw(image)
    for i, line in enumerate(("New colors", "every 100 steps")):
        draw.text((88, 380 + i * 78), line, font=font(KR, 62, 800), fill="#FFFFFF", anchor="ls")
    draw.text((88, 532), "每100级变换景色", font=font(SC, 42, 700), fill=art.FLAME, anchor="ls")
    image.save(OUT / "colors.png", optimize=True)


def rounded(image, box, radius, fill, border=None, width=0):
    """A smooth rounded rectangle."""
    x0, y0, x1, y1 = box
    big = Image.new("RGBA", ((x1 - x0) * 4, (y1 - y0) * 4))
    ImageDraw.Draw(big).rounded_rectangle((0, 0, big.width - 1, big.height - 1), radius * 4, fill=fill,
                                          outline=border, width=width * 4)
    big = big.resize((x1 - x0, y1 - y0), Image.LANCZOS)
    image.paste(big, (x0, y0), big)


def badge(image, x, y, kind, radius):
    """The round sign of a key: 0 turn, 1 climb, 2 the AI button."""
    rounded(image, (x - radius, y - radius, x + radius, y + radius), radius, (MINT, art.FLAME, "#FFFFFF")[kind])
    if kind == 2:
        ImageDraw.Draw(image).text((x, y), "AI", font=font(KR, round(radius * .95), 900), fill=art.INK, anchor="mm")
    else:
        sprite(image, lambda: art.key_icon(kind == 0), x, y, radius / 17)


def board(image, shot, x, y, size):
    """The core unit held for playing; its AI button is on the right side, near the lower end."""
    rounded(image, (x + size - 6, y + round(size * .70), x + size + 9, y + round(size * .90)), 6, "#FFFFFF")
    rounded(image, (x, y, x + size, y + size), 34, SHELL)
    rim = 13
    picture, mask = screen(shot, size - 2 * rim, round(size * .1))
    image.paste(picture, (x + rim, y + rim), mask)
    badge(image, x + size + 40, y + round(size * .80), 2, 24)


def module(image, x, y, size):
    """The Interaction module below the screen: four LEDs, the two buttons, the motion sensor."""
    height = round(size * .86)
    rounded(image, (x, y, x + size, y + height), 30, SHELL)
    for i in range(4):
        at = x + round(size * (.14 + .24 * i))
        rounded(image, (at - 8, y + 17, at + 8, y + 33), 4, "#B9B4AA")
    key = round(size * .33)
    for i, color in enumerate((MINT, art.FLAME)):
        middle, top = x + round(size * (.27 + .46 * i)), y + 58
        glow(image, middle, top + key // 2, round(key * .78), color, .95)
        rounded(image, (middle - key // 2, top, middle - key // 2 + key, top + key), 20, "#FFFFFF", color, 7)
        badge(image, middle, top + key // 2, i, 36)
    rounded(image, (x + size // 2 - 38, y + height - 66, x + size // 2 + 38, y + height + 10), 38, "#FFFFFF", "#D8D2C6", 3)


def controls(shots):
    image = gradient((W, H), NIGHT[0], NIGHT[1])
    sky(image, 70, 12, [(40, 20, 1560, 130), (520, 150, 1120, 800), (1100, 500, 1520, 660)])
    sea(image, 868, 34, NIGHT, .6)
    size, top = 350, 142
    left, right = 88, 1130
    board(image, shots / "classic.png", left, top, size)
    module(image, left, top + size + 6, size)
    board(image, shots / "touch.png", right, top, size)
    for kind in (0, 1):  # over the small signs that the game draws there
        badge(image, right + (295 if kind else 55), top + 290, kind, 28)
    draw = ImageDraw.Draw(image)
    for x, name, chinese in ((left, "With the module", "有按键模块"), (right, "Without it: touch", "没有模块：触摸")):
        draw.text((x + size / 2, 66), name, font=font(KR, 38, 800), fill="#FFFFFF", anchor="ms")
        draw.text((x + size / 2, 112), chinese, font=font(SC, 30, 700), fill=art.FLAME, anchor="ms")
    rows = (("Turn and climb", "转身并登上一级", "Left button, or left half of the screen"),
            ("Climb ahead", "朝前方登上一级", "Right button, or right half of the screen"),
            ("Pause and settings", "暂停并打开设置", "AI button on the right side, near the bottom"))
    for i, (name, chinese, where) in enumerate(rows):
        y = 230 + i * 190
        badge(image, 592, y, i, 40)
        draw.text((652, y - 14), name, font=font(KR, 38, 800), fill="#FFFFFF", anchor="ls")
        draw.text((652, y + 28), chinese, font=font(SC, 30, 700), fill=art.FLAME, anchor="ls")
        draw.text((652, y + 66), where, font=font(KR, 22, 600), fill="#D6E2FF", anchor="ls")
    draw.text((left + size + 20, 770), "The light of a button turns on while you press it.", font=font(KR, 24, 600),
              fill="#D6E2FF", anchor="ls")
    for i, line in enumerate(("Touched areas light up.", "Unplugged in a game? It pauses,", "then goes on by touch.")):
        draw.text((right + size / 2, 560 + i * 36), line, font=font(KR, 24, 600), fill="#D6E2FF", anchor="ms")
    image.save(OUT / "controls.png", optimize=True)


def icon():
    size = 512
    image = gradient((size, size), NIGHT[0], NIGHT[1])
    glow(image, 238, 250, 300, art.FLAME, .75)
    sprite(image, lambda: art.wick(2.0, True), 236, 446, 3.35)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 440, size, size), fill=NIGHT[3])
    draw.rectangle((0, 432, size, 446), fill=NIGHT[5])
    mask = Image.new("L", (size * 2, size * 2))
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, size * 2 - 1, size * 2 - 1), 220, fill=255)
    image.putalpha(ImageChops.lighter(mask.resize((size, size), Image.LANCZOS), Image.new("L", (size, size))))
    image.save(OUT / "icon.png", optimize=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    OUT.mkdir(exist_ok=True)
    folder = Path(sys.argv[1])
    cover()
    modes(folder)
    places(folder)
    controls(folder)
    icon()
