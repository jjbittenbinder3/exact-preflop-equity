"""Draw the whole table as one picture, strongest hands first: every-preflop-matchup.png.

    pip install numpy pillow
    python3 draw-picture.py        (uses the Ubuntu font: change FONT for another variable font)
"""
import csv
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "/usr/share/fonts/truetype/ubuntu/UbuntuSans[wdth,wght].ttf"
rows = list(csv.DictReader(open(os.path.join(HERE, "data/preflop-equity-pairs.csv"))))
hands = list(dict.fromkeys(r["hand_a"] for r in rows))
at = {h: i for i, h in enumerate(hands)}
eq, deals = np.full((169, 169), 50.0), np.zeros((169, 169))
for r in rows:
    a, b, e, n = at[r["hand_a"]], at[r["hand_b"]], float(r["equity_a_pct"]), int(r["deals"])
    eq[a, b], eq[b, a], deals[a, b], deals[b, a] = e, 100 - e, n, n
# strength: the share of the pot against a random hand, every deal counted once
strength = (eq * deals).sum(1) / deals.sum(1)
order = np.argsort(-strength)
grid = eq[np.ix_(order, order)]
names = [hands[i] for i in order]

# blue: the hand on the left is ahead; orange: behind; grey: even
BLUE, MID, ORANGE = np.array([37, 105, 200]), np.array([232, 233, 228]), np.array([226, 92, 24])
def colour(e):
    t = np.clip((np.asarray(e, float) - 50) / 40, -1, 1)[..., None]
    return np.where(t >= 0, MID + (BLUE - MID) * np.abs(t) ** 0.85, MID + (ORANGE - MID) * np.abs(t) ** 0.85).round().astype("uint8")

CELL, L, T = 8, 118, 226
SIDE = 169 * CELL
W, H = L + SIDE + 60, T + SIDE + 150
im = Image.new("RGB", (W, H), (255, 255, 255))
im.paste(Image.fromarray(colour(grid)).resize((SIDE, SIDE), Image.NEAREST), (L, T))
d = ImageDraw.Draw(im)
def font(size, bold=False):
    f = ImageFont.truetype(FONT, size)
    f.set_variation_by_axes([{"Width": 100, "Weight": 700 if bold else 450}[n["name"].decode() if isinstance(n["name"], bytes) else n["name"]] for n in f.get_variation_axes()])
    return f
INK, SOFT = (25, 25, 25), (94, 98, 92)
d.text((L, 34), "Every Texas Hold'em hand against every other", font=font(46, True), fill=INK)
d.text((L, 96), "All-in before the flop. Each square is one matchup, counted over every possible board.", font=font(25), fill=SOFT)
# a name for every eighth hand, and the last
marks = [i for i in range(0, 169, 8)]
for i in marks:
    y = T + i * CELL + CELL // 2
    d.text((L - 12, y), names[i], font=font(20), fill=INK, anchor="rm")
    x = L + i * CELL + CELL // 2
    d.text((x, T - 12), names[i], font=font(20), fill=INK, anchor="ms")
d.text((L, T - 44), "strongest", font=font(20), fill=SOFT, anchor="ls")
d.text((L + SIDE, T - 44), "weakest", font=font(20), fill=SOFT, anchor="rs")
# the pale stripes are the smallest pairs (within 45 and 55% against more than half of the unpaired hands): name them
for h in ("44", "33", "22"):
    d.text((L + SIDE + 10, T + names.index(h) * CELL + CELL // 2), h, font=font(20, True), fill=SOFT, anchor="lm")
# the scale
bw, by = 520, T + SIDE + 44
im.paste(Image.fromarray(colour(np.linspace(10, 90, bw)[None, :].repeat(22, 0))), (L, by))
for e, a in ((10, "lm"), (30, "mm"), (50, "mm"), (70, "mm"), (90, "rm")):
    d.text((L + (e - 10) / 80 * bw, by + 40), f"{e}%", font=font(20), fill=INK, anchor=a)
d.text((L, by - 8), "Share of the pot for the hand on the left", font=font(20), fill=SOFT, anchor="ls")
d.text((L + SIDE, by + 8), "Pale stripes: 44, 33 and 22, near a coin flip against most unpaired hands", font=font(20), fill=SOFT, anchor="rm")
d.text((L + SIDE, by + 40), "gtotutor.com/poker-odds/preflop-equity-table", font=font(22), fill=SOFT, anchor="rm")
out = os.path.join(HERE, "every-preflop-matchup.png")
im.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(out, optimize=True)
print(im.size, os.path.getsize(out) // 1024, "KB; strongest", names[:6], "weakest", names[-4:], "vs random", strength[order[:2]].round(2), strength[order[-1]].round(2))
