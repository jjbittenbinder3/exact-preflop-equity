"""Turn the counts from exact-preflop-equity.c into the CSV and JSON files in data/.

    python3 make-tables.py counts.txt [folder]
"""
import json
import os
import sys

BOARDS = 1712304  # five cards from the 48 that are left: C(48, 5)
RANKS = "AKQJT98765432"
# the usual chart, row by row: pairs on the diagonal, suited hands above it, offsuit below
HANDS = [RANKS[r] + RANKS[c] + ("" if r == c else "s") if c >= r else RANKS[c] + RANKS[r] + "o" for r in range(13) for c in range(13)]

at = {h: i for i, h in enumerate(HANDS)}
grid = [[50.0] * 169 for _ in HANDS]
lines = ["hand_a,hand_b,deals,win_a_pct,tie_pct,win_b_pct,equity_a_pct"]
for line in open(sys.argv[1]):
    a, b, *counts = line.split()
    deals, win, tie = map(int, counts)
    total = deals * BOARDS
    # (a hand against itself wins as often as it loses: both numbers count one side)
    equity = 50.0 if a == b else 100 * (win + tie / 2) / total
    grid[at[a]][at[b]], grid[at[b]][at[a]] = equity, 100 - equity
    lines.append(f"{a},{b},{deals},{100 * win / total:.4f},{100 * tie / total:.4f},{100 * (1 - (win + tie) / total):.4f},{equity:.4f}")
assert len(lines) == 1 + 169 * 170 // 2

out = sys.argv[2] if len(sys.argv) > 2 else "data"
os.makedirs(out, exist_ok=True)
with open(f"{out}/preflop-equity-pairs.csv", "w") as f:
    f.write("\n".join(lines) + "\n")
with open(f"{out}/preflop-equity-169x169.csv", "w") as f:
    f.write(",".join(["", *HANDS]) + "\n")
    for h, row in zip(HANDS, grid):
        f.write(",".join([h, *(f"{x:.4f}" for x in row)]) + "\n")
with open(f"{out}/preflop-equity-169x169.json", "w") as f:
    json.dump({"source": "https://gtotutor.com/poker-odds/preflop-equity-table/", "hands": HANDS, "equity": [[round(x, 4) for x in row] for row in grid]}, f, separators=(",", ":"))
