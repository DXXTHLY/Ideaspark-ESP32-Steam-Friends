// qr.h - tiny QR code generator (byte mode, low error correction, versions 1-6).
#pragma once
#include <Arduino.h>

#define QR_MAX 41                     // version 6 is 41x41 modules

struct QR {
  uint8_t size;                       // modules per side, 0 if the text didn't fit
  uint8_t m[QR_MAX][QR_MAX / 8 + 1];  // 1 bit per module, 1 = dark
  bool dark(int x, int y) const { return m[y][x >> 3] >> (x & 7) & 1; }
};

bool qr_make(QR& q, const char* text);
