// qr.cpp - QR code generator following the ISO 18004 layout rules.
// Only what this project needs: byte mode, error correction level L, versions 1-6.
#include "qr.h"

static const uint8_t TOTAL[7]  = { 0, 26, 44, 70, 100, 134, 172 };   // codewords per version
static const uint8_t ECC[7]    = { 0, 7, 10, 15, 20, 26, 18 };       // ECC codewords per block (level L)
static const uint8_t BLOCKS[7] = { 0, 1, 1, 1, 1, 1, 2 };
static const uint8_t ALIGN[7]  = { 0, 0, 18, 22, 26, 30, 34 };       // second alignment position

static uint8_t grid[QR_MAX][QR_MAX], func[QR_MAX][QR_MAX];
static int N;

static void setf(int x, int y, bool d) { grid[y][x] = d; func[y][x] = 1; }

static uint8_t gmul(uint8_t x, uint8_t y) {                        // multiply in GF(256)
  uint8_t z = 0;
  for (int i = 7; i >= 0; i--) { z = (z << 1) ^ ((z >> 7) * 0x1D); z ^= ((y >> i) & 1) * x; }
  return z;
}
static void rs_ecc(const uint8_t* data, int len, int deg, uint8_t* out) {
  uint8_t gen[32] = {};
  gen[deg - 1] = 1;
  uint8_t root = 1;
  for (int i = 0; i < deg; i++) {
    for (int j = 0; j < deg; j++) { gen[j] = gmul(gen[j], root); if (j + 1 < deg) gen[j] ^= gen[j + 1]; }
    root = gmul(root, 2);
  }
  memset(out, 0, deg);
  for (int i = 0; i < len; i++) {
    uint8_t f = data[i] ^ out[0];
    memmove(out, out + 1, deg - 1);
    out[deg - 1] = 0;
    for (int j = 0; j < deg; j++) out[j] ^= gmul(gen[j], f);
  }
}

static void finder(int cx, int cy) {
  for (int dy = -4; dy <= 4; dy++)
    for (int dx = -4; dx <= 4; dx++) {
      int x = cx + dx, y = cy + dy;
      if (x < 0 || y < 0 || x >= N || y >= N) continue;
      int d = max(abs(dx), abs(dy));
      setf(x, y, d != 2 && d != 4);
    }
}
static void alignment(int cx, int cy) {
  for (int dy = -2; dy <= 2; dy++)
    for (int dx = -2; dx <= 2; dx++) setf(cx + dx, cy + dy, max(abs(dx), abs(dy)) != 1);
}
static void format_bits(int mask) {
  int data = (1 << 3) | mask, rem = data;                         // level L = 01
  for (int i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
  int bits = ((data << 10) | rem) ^ 0x5412;
  auto b = [&](int i) { return (bits >> i) & 1; };
  for (int i = 0; i <= 5; i++) setf(8, i, b(i));
  setf(8, 7, b(6)); setf(8, 8, b(7)); setf(7, 8, b(8));
  for (int i = 9; i < 15; i++) setf(14 - i, 8, b(i));
  for (int i = 0; i < 8; i++) setf(N - 1 - i, 8, b(i));
  for (int i = 8; i < 15; i++) setf(8, N - 15 + i, b(i));
  setf(8, N - 8, 1);                                              // the "dark module"
}
static bool masked(int m, int x, int y) {
  switch (m) {
    case 0: return (x + y) % 2 == 0;
    case 1: return y % 2 == 0;
    case 2: return x % 3 == 0;
    case 3: return (x + y) % 3 == 0;
    case 4: return (x / 3 + y / 2) % 2 == 0;
    case 5: return x * y % 2 + x * y % 3 == 0;
    case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
    default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
  }
}
static void apply_mask(int m) {
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (!func[y][x] && masked(m, x, y)) grid[y][x] ^= 1;
}
static long penalty() {                                           // how hard the code is to scan
  long p = 0;
  for (int pass = 0; pass < 2; pass++)
    for (int a = 0; a < N; a++) {
      int run = 1;
      for (int b = 1; b < N; b++) {
        uint8_t c = pass ? grid[b][a] : grid[a][b], prev = pass ? grid[b - 1][a] : grid[a][b - 1];
        if (c == prev) { if (++run == 5) p += 3; else if (run > 5) p++; } else run = 1;
      }
      for (int b = 0; b + 6 < N; b++) {                           // finder-like 1:1:3:1:1 runs
        bool hit = true;
        static const uint8_t pat[7] = { 1, 0, 1, 1, 1, 0, 1 };
        for (int k = 0; k < 7 && hit; k++) hit = (pass ? grid[b + k][a] : grid[a][b + k]) == pat[k];
        if (hit) p += 40;
      }
    }
  int dark = 0;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    dark += grid[y][x];
    if (x + 1 < N && y + 1 < N && grid[y][x] == grid[y][x + 1] && grid[y][x] == grid[y + 1][x] && grid[y][x] == grid[y + 1][x + 1]) p += 3;
  }
  int total = N * N;
  p += (abs(dark * 20 - total * 10) + total - 1) / total * 10 - 10;
  return p;
}

bool qr_make(QR& q, const char* text) {
  int len = strlen(text), ver = 1;
  while (ver <= 6 && (TOTAL[ver] - ECC[ver] * BLOCKS[ver]) < len + 2) ver++;
  q.size = 0;
  if (ver > 6) return false;
  N = 17 + 4 * ver;
  int cap = TOTAL[ver] - ECC[ver] * BLOCKS[ver];

  // data codewords: mode 0100, 8-bit length, bytes, terminator, padding
  uint8_t data[172] = {};
  int bit = 0;
  auto put = [&](int v, int n) { for (int i = n - 1; i >= 0; i--, bit++) if ((v >> i) & 1) data[bit >> 3] |= 0x80 >> (bit & 7); };
  put(4, 4); put(len, 8);
  for (int i = 0; i < len; i++) put((uint8_t)text[i], 8);
  put(0, min(4, cap * 8 - bit));
  bit = (bit + 7) & ~7;
  for (uint8_t pad = 0xEC; bit < cap * 8; pad ^= 0xEC ^ 0x11) put(pad, 8);

  // error correction, then interleave the blocks
  int nb = BLOCKS[ver], dlen = cap / nb, e = ECC[ver];
  uint8_t ecc[2][32], all[172];
  for (int b = 0; b < nb; b++) rs_ecc(data + b * dlen, dlen, e, ecc[b]);
  int k = 0;
  for (int i = 0; i < dlen; i++) for (int b = 0; b < nb; b++) all[k++] = data[b * dlen + i];
  for (int i = 0; i < e; i++) for (int b = 0; b < nb; b++) all[k++] = ecc[b][i];

  // fixed patterns
  memset(grid, 0, sizeof(grid)); memset(func, 0, sizeof(func));
  for (int i = 0; i < N; i++) { setf(6, i, i % 2 == 0); setf(i, 6, i % 2 == 0); }
  finder(3, 3); finder(N - 4, 3); finder(3, N - 4);
  if (ver > 1) alignment(ALIGN[ver], ALIGN[ver]);
  format_bits(0);

  // data in the zig-zag order
  int i = 0;
  for (int right = N - 1; right >= 1; right -= 2) {
    if (right == 6) right = 5;
    for (int v = 0; v < N; v++)
      for (int j = 0; j < 2; j++) {
        int x = right - j;
        bool up = ((right + 1) & 2) == 0;
        int y = up ? N - 1 - v : v;
        if (!func[y][x] && i < k * 8) { grid[y][x] = (all[i >> 3] >> (7 - (i & 7))) & 1; i++; }
      }
  }

  // try all 8 masks and keep the easiest one to scan
  int best = 0; long best_p = LONG_MAX;
  for (int m = 0; m < 8; m++) {
    apply_mask(m); format_bits(m);
    long p = penalty();
    if (p < best_p) { best_p = p; best = m; }
    apply_mask(m);
  }
  apply_mask(best); format_bits(best);

  q.size = N;
  memset(q.m, 0, sizeof(q.m));
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (grid[y][x]) q.m[y][x >> 3] |= 1 << (x & 7);
  return true;
}
