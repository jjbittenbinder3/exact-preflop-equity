/* Exact all-in odds of every starting hand class against every other: all 2,598,960 boards for every pair of
 * two-card hands that can be dealt together. Prints one line per pair of classes: hand, hand, deals (pairs of
 * two-card hands), and how many of deals x 1,712,304 boards the first hand wins and ties.
 *
 *   gcc -O3 -march=native -o exact exact-preflop-equity.c && ./exact > counts.txt
 *   python3 make-tables.py counts.txt        (writes the files in data/)
 *
 * Boards that differ only in which suit is which are done once and counted as often as they come (134,459 instead
 * of 2.6 million): over a whole class against a whole class that gives the same sums.
 */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NC 1326
#define BLOCK 512
static int ca[NC], cb[NC], cls[NC];
static const char *R = "AKQJT98765432";

static inline uint32_t top(uint32_t m, int n) { uint32_t o = 0; while (n-- && m) { uint32_t b = 1u << (31 - __builtin_clz(m)); o |= b; m ^= b; } return o; }
static inline uint32_t straight(uint32_t m) { m = (m << 1) | ((m >> 12) & 1); m &= m >> 1; m &= m >> 2; m &= m >> 1; return m ? 32 - __builtin_clz(m) : 0; }

/* sm: the ranks held in each suit (bit 12 is the ace) */
static int value(const uint32_t *sm) {
  uint32_t a = sm[0], b = sm[1], c = sm[2], d = sm[3], one = a | b | c | d;
  uint32_t two = (a & b) | (c & d) | ((a | b) & (c | d)), three = (a & b & (c | d)) | (c & d & (a | b)), four = a & b & c & d, s;
  int fl = -1;
  for (int k = 0; k < 4; k++) if (__builtin_popcount(sm[k]) >= 5) fl = k;
  if (fl >= 0 && (s = straight(sm[fl]))) return (8 << 26) | s;
  if (four) { uint32_t q = top(four, 1); return (7 << 26) | (q << 13) | top(one & ~q, 1); }
  if (three) { uint32_t t = top(three, 1), p = top(two & ~t, 1); if (p) return (6 << 26) | (t << 13) | p; }
  if (fl >= 0) return (5 << 26) | top(sm[fl], 5);
  if ((s = straight(one))) return (4 << 26) | s;
  if (three) { uint32_t t = top(three, 1); return (3 << 26) | (t << 13) | top(one & ~t, 2); }
  if (two) { uint32_t p = top(two, 2); if (p & (p - 1)) return (2 << 26) | (p << 13) | top(one & ~p, 1); return (1 << 26) | (p << 13) | top(one & ~p, 3); }
  return top(one, 5);
}

static int cmp(const void *x, const void *y) { uint32_t a = *(const uint32_t *)x, b = *(const uint32_t *)y; return a < b ? -1 : a > b; }

/* the smallest way to write a board over all 24 ways to name the suits */
static uint32_t canon(const int *c) {
  static int perm[24][4], ready = 0;
  if (!ready) { int n = 0; for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) { int l = 6 - i - j - k; if (i != j && j != k && i != k && l >= 0 && l < 4 && l != i && l != j && l != k) { int p[4] = {i, j, k, l}; memcpy(perm[n++], p, sizeof p); } } ready = 1; }
  uint32_t best = UINT_MAX;
  for (int p = 0; p < 24; p++) {
    int x[5];
    for (int i = 0; i < 5; i++) x[i] = (c[i] & ~3) | perm[p][c[i] & 3];
    for (int i = 1; i < 5; i++) for (int j = i; j && x[j - 1] > x[j]; j--) { int t = x[j]; x[j] = x[j - 1]; x[j - 1] = t; }
    uint32_t k = 0;
    for (int i = 0; i < 5; i++) k = k << 6 | x[i];
    if (k < best) best = k;
  }
  return best;
}

static int32_t va[NC][BLOCK] __attribute__((aligned(64))), vb[NC][BLOCK] __attribute__((aligned(64))), w[BLOCK] __attribute__((aligned(64)));
static int64_t win[169][169], tie[169][169];
static int64_t deals[169][169];

int main(void) {
  int n = 0;
  for (int x = 0; x < 52; x++) for (int y = x + 1; y < 52; y++, n++) { /* card = 4 x (12 - rank row) + suit */
    ca[n] = x; cb[n] = y;
    int lo = 12 - x / 4, hi = 12 - y / 4; /* rows of R, y is the higher card */
    cls[n] = lo == hi ? hi * 13 + hi : (x & 3) == (y & 3) ? hi * 13 + lo : lo * 13 + hi;
  }
  uint32_t *key = malloc(2598960 * sizeof *key), nb = 0;
  for (int a = 0; a < 52; a++) for (int b = a + 1; b < 52; b++) for (int c = b + 1; c < 52; c++) for (int d = c + 1; d < 52; d++) for (int e = d + 1; e < 52; e++) { int x[5] = {a, b, c, d, e}; key[nb++] = canon(x); }
  qsort(key, nb, sizeof *key, cmp);
  uint32_t i = 0, boards = 0;
  while (i < nb) {
    int m = 0;
    for (; m < BLOCK && i < nb; m++, boards++) {
      uint32_t k = key[i], j = i, sm[4] = {0};
      while (j < nb && key[j] == k) j++;
      w[m] = j - i; i = j;
      uint64_t used = 0;
      for (int q = 0; q < 5; q++, k >>= 6) { int c = k & 63; used |= 1ull << c; sm[c & 3] |= 1u << (c >> 2); }
      for (int h = 0; h < NC; h++) {
        if ((used >> ca[h] | used >> cb[h]) & 1) { va[h][m] = -1; vb[h][m] = INT_MAX; continue; }
        uint32_t t[4] = {sm[0], sm[1], sm[2], sm[3]};
        t[ca[h] & 3] |= 1u << (ca[h] >> 2); t[cb[h] & 3] |= 1u << (cb[h] >> 2);
        va[h][m] = vb[h][m] = value(t);
      }
    }
    for (int x = 0; x < NC; x++) for (int y = 0; y < NC; y++) {
      if (cls[x] > cls[y] || ca[x] == ca[y] || ca[x] == cb[y] || cb[x] == ca[y] || cb[x] == cb[y]) continue;
      int32_t W = 0, T = 0;
      for (int q = 0; q < m; q++) { W += w[q] & -(va[x][q] > vb[y][q]); T += w[q] & -(va[x][q] == vb[y][q]); }
      win[cls[x]][cls[y]] += W; tie[cls[x]][cls[y]] += T;
    }
  }
  fprintf(stderr, "%u boards up to suits\n", boards);
  for (int x = 0; x < NC; x++) for (int y = 0; y < NC; y++) if (cls[x] <= cls[y] && ca[x] != ca[y] && ca[x] != cb[y] && cb[x] != ca[y] && cb[x] != cb[y]) deals[cls[x]][cls[y]]++;
  for (int x = 0; x < 169; x++) for (int y = x; y < 169; y++) {
    char nm[2][4] = {{0}};
    for (int q = 0; q < 2; q++) { int c = q ? y : x, r = c / 13, s = c % 13; int hi = r < s ? r : s, lo = r < s ? s : r; nm[q][0] = R[hi]; nm[q][1] = R[lo]; if (r != s) nm[q][2] = r < s ? 's' : 'o'; }
    printf("%s %s %ld %ld %ld\n", nm[0], nm[1], (long)deals[x][y], (long)win[x][y], (long)tie[x][y]);
  }
  return 0;
}
