// Small QR Code encoder for the setup screen (byte mode, error correction M, versions 1-6, up to 106 bytes).
// Written for this project; follows the QR Code Model 2 standard (ISO/IEC 18004). Usage:
//   QR q; if (q.encode("WIFI:T:WPA;S:NextBoat;P:abc12345;;")) { for y,x: q.get(x, y) }
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

struct QR {
  static const int MAXV = 6, MAXS = 4 * MAXV + 17;   // 41 x 41
  int size = 0, version = 0;
  uint8_t mod[MAXS][MAXS];   // 1 = dark
  uint8_t fn[MAXS][MAXS];    // 1 = function pattern (not data)

  bool get(int x, int y) const { return x >= 0 && y >= 0 && x < size && y < size && mod[y][x]; }

  bool encode(const char* text) {
    int len = strlen(text);
    static const int8_t QECC[7] = {0, 10, 16, 26, 18, 24, 16};   // codewords per block, level M
    static const int8_t QBLK[7] = {0, 1, 1, 1, 2, 2, 4};         // blocks, level M
    int v = 1;
    for (; v <= MAXV; v++) if (4 + 8 + len * 8 <= dataCw(v, QECC, QBLK) * 8) break;
    if (v > MAXV) return false;
    version = v; size = 4 * v + 17;
    int nData = dataCw(v, QECC, QBLK), nRaw = rawMods(v) / 8;
    // ---- bit stream ----
    uint8_t data[140]; memset(data, 0, sizeof data);
    int bit = 0;
    auto put = [&](uint32_t val, int n) { for (int i = n - 1; i >= 0; i--, bit++) if ((val >> i) & 1) data[bit >> 3] |= 0x80 >> (bit & 7); };
    put(4, 4); put(len, 8);
    for (int i = 0; i < len; i++) put((uint8_t)text[i], 8);
    int cap = nData * 8;
    put(0, (cap - bit) < 4 ? cap - bit : 4);
    bit = (bit + 7) & ~7;
    for (uint8_t pad = 0xEC; bit < cap; pad ^= 0xEC ^ 0x11) put(pad, 8);
    // ---- error correction, interleave ----
    int nb = QBLK[v], ecl = QECC[v], shortLen = nRaw / nb, nShort = nb - nRaw % nb;
    uint8_t gen[32]; rsGen(ecl, gen);
    uint8_t blocks[4][80]; int blen[4];
    for (int i = 0, k = 0; i < nb; i++) {
      int dl = shortLen - ecl + (i < nShort ? 0 : 1);
      memcpy(blocks[i], data + k, dl); k += dl; blen[i] = dl;
      rsRem(blocks[i], dl, gen, ecl, blocks[i] + dl);
    }
    uint8_t out[180]; int o = 0;
    for (int i = 0; i <= shortLen - ecl; i++)
      for (int j = 0; j < nb; j++) if (i < blen[j]) out[o++] = blocks[j][i];
    for (int i = 0; i < ecl; i++)
      for (int j = 0; j < nb; j++) out[o++] = blocks[j][blen[j] + i];
    // ---- place modules ----
    memset(mod, 0, sizeof mod); memset(fn, 0, sizeof fn);
    drawFunction();
    int i = 0;
    for (int right = size - 1; right >= 1; right -= 2) {
      if (right == 6) right = 5;
      for (int vert = 0; vert < size; vert++)
        for (int j = 0; j < 2; j++) {
          int x = right - j; bool up = ((right + 1) & 2) == 0;
          int y = up ? size - 1 - vert : vert;
          if (!fn[y][x] && i < o * 8) { mod[y][x] = (out[i >> 3] >> (7 - (i & 7))) & 1; i++; }
        }
    }
    // ---- pick the mask with the lowest penalty ----
    int best = 0; long bestP = 0x7fffffff;
    for (int m = 0; m < 8; m++) {
      applyMask(m); drawFormat(m);
      long p = penalty();
      if (p < bestP) { bestP = p; best = m; }
      applyMask(m);   // undo (XOR)
    }
    applyMask(best); drawFormat(best);
    return true;
  }

 private:
  static int rawMods(int v) {
    int r = (16 * v + 128) * v + 64;
    if (v >= 2) { int na = v / 7 + 2; r -= (25 * na - 10) * na - 55; }
    return r;
  }
  static int dataCw(int v, const int8_t* E, const int8_t* B) { return rawMods(v) / 8 - E[v] * B[v]; }
  static uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t z = 0;
    for (int i = 7; i >= 0; i--) { z = (z << 1) ^ ((z >> 7) * 0x1D); z ^= ((b >> i) & 1) * a; }
    return z;
  }
  static void rsGen(int deg, uint8_t* g) {
    memset(g, 0, deg); g[deg - 1] = 1; uint8_t root = 1;
    for (int i = 0; i < deg; i++) {
      for (int j = 0; j < deg; j++) { g[j] = gmul(g[j], root); if (j + 1 < deg) g[j] ^= g[j + 1]; }
      root = gmul(root, 0x02);
    }
  }
  static void rsRem(const uint8_t* d, int n, const uint8_t* g, int deg, uint8_t* r) {
    memset(r, 0, deg);
    for (int i = 0; i < n; i++) {
      uint8_t f = d[i] ^ r[0];
      memmove(r, r + 1, deg - 1); r[deg - 1] = 0;
      for (int j = 0; j < deg; j++) r[j] ^= gmul(g[j], f);
    }
  }
  void setF(int x, int y, bool dark) { mod[y][x] = dark; fn[y][x] = 1; }
  void finder(int cx, int cy) {
    for (int dy = -4; dy <= 4; dy++)
      for (int dx = -4; dx <= 4; dx++) {
        int x = cx + dx, y = cy + dy; if (x < 0 || y < 0 || x >= size || y >= size) continue;
        int d = dx < 0 ? -dx : dx; int e = dy < 0 ? -dy : dy; int dist = d > e ? d : e;
        setF(x, y, dist != 2 && dist != 4);
      }
  }
  void drawFunction() {
    for (int i = 0; i < size; i++) { setF(6, i, i % 2 == 0); setF(i, 6, i % 2 == 0); }
    finder(3, 3); finder(size - 4, 3); finder(3, size - 4);
    if (version >= 2) {
      int p[2] = {6, size - 7};
      for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) {
        if ((a == 0 && b == 0) || (a == 0 && b == 1) || (a == 1 && b == 0)) continue;   // corners with finders
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
          int d = dx < 0 ? -dx : dx, e = dy < 0 ? -dy : dy;
          setF(p[a] + dx, p[b] + dy, (d > e ? d : e) != 1);
        }
      }
    }
    drawFormat(0);   // reserve format areas
  }
  void drawFormat(int mask) {
    int dataBits = (0 << 3) | mask;   // level M = 00
    int rem = dataBits;
    for (int i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    int bits = ((dataBits << 10) | rem) ^ 0x5412;
    for (int i = 0; i <= 5; i++) setF(8, i, (bits >> i) & 1);
    setF(8, 7, (bits >> 6) & 1); setF(8, 8, (bits >> 7) & 1); setF(7, 8, (bits >> 8) & 1);
    for (int i = 9; i < 15; i++) setF(14 - i, 8, (bits >> i) & 1);
    for (int i = 0; i < 8; i++) setF(size - 1 - i, 8, (bits >> i) & 1);
    for (int i = 8; i < 15; i++) setF(8, size - 15 + i, (bits >> i) & 1);
    setF(8, size - 8, true);   // dark module
  }
  void applyMask(int m) {
    for (int y = 0; y < size; y++) for (int x = 0; x < size; x++) {
      if (fn[y][x]) continue;
      bool inv;
      switch (m) {
        case 0: inv = (x + y) % 2 == 0; break;
        case 1: inv = y % 2 == 0; break;
        case 2: inv = x % 3 == 0; break;
        case 3: inv = (x + y) % 3 == 0; break;
        case 4: inv = (x / 3 + y / 2) % 2 == 0; break;
        case 5: inv = x * y % 2 + x * y % 3 == 0; break;
        case 6: inv = (x * y % 2 + x * y % 3) % 2 == 0; break;
        default: inv = ((x + y) % 2 + x * y % 3) % 2 == 0; break;
      }
      mod[y][x] ^= inv;
    }
  }
  long penalty() {   // rules 1, 2 and 4 of the standard (finder-like rule 3 left out; any mask decodes)
    long p = 0; int dark = 0;
    for (int y = 0; y < size; y++) {
      int run = 1;
      for (int x = 1; x <= size; x++) {
        if (x < size && mod[y][x] == mod[y][x - 1]) run++;
        else { if (run >= 5) p += run - 2; run = 1; }
      }
    }
    for (int x = 0; x < size; x++) {
      int run = 1;
      for (int y = 1; y <= size; y++) {
        if (y < size && mod[y][x] == mod[y - 1][x]) run++;
        else { if (run >= 5) p += run - 2; run = 1; }
      }
    }
    for (int y = 0; y + 1 < size; y++) for (int x = 0; x + 1 < size; x++) {
      int c = mod[y][x];
      if (mod[y][x + 1] == c && mod[y + 1][x] == c && mod[y + 1][x + 1] == c) p += 3;
    }
    for (int y = 0; y < size; y++) for (int x = 0; x < size; x++) dark += mod[y][x];
    int total = size * size, k = (abs(dark * 20 - total * 10) + total - 1) / total - 1;
    return p + (k > 0 ? k : 0) * 10;
  }
};
