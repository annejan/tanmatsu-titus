#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Draws the app's icons (metadata/icon16.png, icon32.png, icon64.png): a
# fox's head over desert dunes at sunset.
# Own art, nothing from the game. Run from the repository root.
from PIL import Image, ImageDraw

S = 16  # drawn at 64 units, S times as large, then made small


def p(*xy):
    return [(x * S, y * S) for x, y in xy]


def r(*v):
    return tuple(x * S for x in v)


img = Image.new("RGBA", (64 * S, 64 * S), (0, 0, 0, 0))
mask = Image.new("L", img.size, 0)
ImageDraw.Draw(mask).rounded_rectangle((0, 0, 64 * S - 1, 64 * S - 1), 10 * S, fill=255)
art = Image.new("RGBA", img.size, (250, 176, 84, 255))
d = ImageDraw.Draw(art)
d.ellipse(r(36, 4, 58, 26), fill=(255, 232, 150, 255))
d.ellipse(r(-24, 44, 46, 90), fill=(206, 122, 58, 255))
d.ellipse(r(20, 48, 90, 96), fill=(178, 96, 48, 255))
# ears, head, cheeks, eyes, nose
d.polygon(p((10, 8), (28, 22), (14, 34)), fill=(196, 74, 22, 255))
d.polygon(p((54, 8), (36, 22), (50, 34)), fill=(196, 74, 22, 255))
d.polygon(p((13, 14), (24, 23), (16, 30)), fill=(60, 30, 24, 255))
d.polygon(p((51, 14), (40, 23), (48, 30)), fill=(60, 30, 24, 255))
d.polygon(p((12, 26), (24, 19), (40, 19), (52, 26), (50, 38), (32, 58), (14, 38)), fill=(226, 98, 30, 255))
d.polygon(p((12, 34), (26, 38), (32, 58), (15, 42)), fill=(255, 244, 226, 255))
d.polygon(p((52, 34), (38, 38), (32, 58), (49, 42)), fill=(255, 244, 226, 255))
d.ellipse(r(20, 28, 27, 36), fill=(30, 22, 24, 255))
d.ellipse(r(37, 28, 44, 36), fill=(30, 22, 24, 255))
d.ellipse(r(22, 29, 24, 31), fill=(255, 255, 255, 255))
d.ellipse(r(39, 29, 41, 31), fill=(255, 255, 255, 255))
d.ellipse(r(27, 50, 37, 58), fill=(30, 22, 24, 255))
img.paste(art, (0, 0), mask)

for size in (16, 32, 64):
    img.resize((size, size), Image.LANCZOS).save(f"metadata/icon{size}.png")
