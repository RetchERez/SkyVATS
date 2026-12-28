# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""The 1920x1080 title picture: python tools/title.py"""
import pathlib
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
W, H = 1920, 1080
OUT = ROOT / "release/SkyVATS_v1.1.0/images"
SHOT = ROOT / "release/SkyVATS_v1.1.0/images-4K/01-choose-a-limb.jpg"
INFO = ["Slow time, aim at limbs", "Queue your strikes", "Cripple or sever", "Melee, bows and spells", "Keyboard and gamepad"]
SMALL = "Skyrim Special Edition 1.7.104"


def font(size, weight):
    f = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf", size)
    f.set_variation_by_axes([weight, 87])
    return f


def words(image):
    d = ImageDraw.Draw(image)
    big, gap = font(176, 700), 14
    width = sum(big.getlength(c) + gap for c in "SkyVATS") - gap
    x = (W - width) / 2
    for c in "SkyVATS":
        d.text((x, 196), c, font=big, fill="white", anchor="ls")
        x += big.getlength(c) + gap
    y = H - 64
    d.text((72, y), SMALL, font=font(26, 400), fill=(190, 197, 206), anchor="ls")
    for line in reversed(INFO):
        y -= 50
        d.text((72, y), line, font=font(34, 600), fill="white", anchor="ls")
    return image


OUT.mkdir(parents=True, exist_ok=True)
down = 150  # the shot starts lower, so that the title has the top for itself
shot = Image.open(SHOT).convert("RGB").resize((W, H), Image.LANCZOS)
back = Image.new("RGB", (W, H), (8, 9, 11))
back.paste(shot, (0, down))
shade = Image.new("L", (W, H))
px = shade.load()
smooth = lambda t: (lambda t: t * t * (3 - 2 * t))(min(1, max(0, t)))
for y in range(H):
    top = 1 - smooth((y - 262) / 110)
    for x in range(W):
        corner = 0.85 * smooth((y - 580) / 160) * (1 - smooth((x - 300) / 140))
        px[x, y] = int(255 * max(top, corner))
back.paste((8, 9, 11), (0, 0), shade)
words(back).save(OUT / "SkyVATS-title-1920x1080.png")
words(Image.new("RGBA", (W, H), (255, 255, 255, 0))).save(OUT / "SkyVATS-title-words-only-1920x1080.png")
