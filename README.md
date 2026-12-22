# Exact preflop equity: every Texas Hold'em hand against every other

The all-in odds before the flop for each of the 169 starting hands against each of the others: 14,196 matchups. Every
number is counted over all 1,712,304 boards for every way the two hands can be dealt. Nothing is simulated or rounded
from a sample.

![Heat map: every starting hand against every other, strongest first](every-preflop-matchup.png)

Percent of the pot the hand on the left wins (a split pot counts as half):

|     | vs AA | vs QQ | vs AKo | vs JTs | vs 22 |
|-----|------:|------:|-------:|-------:|------:|
| KK  | 18.05 | 81.93 |  69.88 |  80.25 | 81.81 |
| AKs | 12.14 | 46.05 |  52.49 |  62.01 | 49.89 |
| AKo |  6.83 | 43.24 |  50.00 |  59.49 | 47.35 |
| JTs | 21.16 | 18.33 |  40.51 |  50.00 | 53.84 |
| 76s | 22.47 | 22.06 |  41.57 |  36.22 | 53.30 |
| 72o | 11.80 | 11.65 |  32.44 |  29.12 | 32.59 |

To look up a single matchup, use the [table on gtotutor.com](https://gtotutor.com/poker-odds/preflop-equity-table/?ref=github).

## Files

| File | What is in it |
|---|---|
| `data/preflop-equity-pairs.csv` | One row for each matchup: wins, ties and equity, and the number of ways to deal it |
| `data/preflop-equity-169x169.csv` | The equities as a grid: the row is the hand you hold |
| `data/preflop-equity-169x169.json` | The same grid, with its list of hands |
| `exact-preflop-equity.c` | The program that counted them (about 100 lines, no libraries) |
| `make-tables.py` | Turns its output into the three files |
| `draw-picture.py` | Draws the picture above |

```python
import json

table = json.load(open("data/preflop-equity-169x169.json"))
index = {hand: i for i, hand in enumerate(table["hands"])}

def equity(a, b):
    return table["equity"][index[a]][index[b]]

print(equity("QQ", "AKo"))  # 56.7577
```

## Some things in it

- The hand that does best against aces is 65s, with 22.50%. The worst is A9o, with 6.22%.
- The most one-sided matchup is KK against K2o: 94.63%.
- The closest is 66 against 98s: 50.006 to 49.994.
- A pair of twos is ahead of offsuit ace king (52.65%) and behind suited jack ten (46.16%).

## Run it yourself

```
gcc -O3 -march=native -o exact exact-preflop-equity.c && ./exact > counts.txt
python3 make-tables.py counts.txt
```

It takes about 40 seconds on one core of a 2023 laptop and writes exactly the files in `data/`.

## How it works

Done the obvious way, this is 1,326 x 1,225 / 2 pairs of hands times 1.7 million boards: 1.4 trillion showdowns. Three
things make it small:

1. **Boards that differ only in the names of the suits are done once.** There are 2,598,960 boards but only 134,459
   different ones up to suits. Each is counted as often as it comes up. A single pair of hands would come out wrong this
   way, but the sum over a whole class against a whole class (all of AKs against all of QQ) is the same, because
   renaming the suits only moves you around inside the two classes.
2. **Each hand is valued once per board, not once per opponent.** That is 1,326 evaluations a board. Comparing two hands
   is then comparing two integers.
3. **The comparisons have no branches.** A hand that uses a card on the board gets a value that loses and ties against
   nothing, so the inner loop is a plain sum over 512 boards at a time and the compiler can vectorise it.

## Was it checked?

A separate program that deals random boards agreed on the four matchups we tried, 400,000 deals each: JTs against AA
21.05% (21.16% here), QQ against AKs 53.99% (53.95%), AKo against AQo 74.40% (74.39%) and 76s against A5s 43.89% (43.93%).
The differences are the size you expect from that many random deals. If you find a mistake, please open an issue.

## Using it

The code is under the MIT licence. The numbers are free to use for anything, in your own software too. A link to
[the table](https://gtotutor.com/poker-odds/preflop-equity-table/) is appreciated, so people can find where they came from.

Made for [GTO Tutor](https://gtotutor.com/?ref=github), my free poker study site: preflop charts, push/fold charts, calculators and
a solver that runs in the browser. It is for adults 21+ and is a study tool: no real-money gambling, no prizes.
