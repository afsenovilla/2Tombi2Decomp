#!/usr/bin/env python3
"""android_icon.py DISC RESDIR: the Android app's icon, the Crying Fruit of the player's disc on the menu's parchment, as
RESDIR/mipmap-*/ic_launcher.png (git-ignored: a picture of the game is never committed).  Needs Pillow."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw
import launcher_art as A
ICON = 0x139                    # tools/launcher_look.py SPRITES
with A.Disc(sys.argv[1]) as d:
    w, h, px = A.MenuArt(d, d.file("MAIN.EXE")).sprite(ICON)
fruit = Image.frombytes("RGBA", (w, h), px)
S = 768
card = Image.new("RGBA", (S, S))
g = ImageDraw.Draw(card)
g.rounded_rectangle((8, 8, S - 9, S - 9), 150, fill="#3f2c10")
for i in range(60):
    k = i / 59
    c = tuple(round(a + (b - a) * k) for a, b in zip((0xa9, 0x85, 0x44), (0xf6, 0xe3, 0xa0)))
    g.rounded_rectangle((28 + i * 2, 28 + i * 2, S - 29 - i * 2, S - 29 - i * 2), 135 - i, fill=c)
k = 540 // max(w, h)
big = fruit.resize((w * k, h * k), Image.NEAREST)
card.alpha_composite(big, ((S - w * k) // 2, (S - h * k) // 2))
for name, n in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
    o = os.path.join(sys.argv[2], "mipmap-" + name)
    os.makedirs(o, exist_ok=True)
    card.resize((n, n), Image.LANCZOS).save(os.path.join(o, "ic_launcher.png"))
