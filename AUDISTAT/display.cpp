// display.cpp - ST7789 driver + strip renderer + drawing toolkit.
#include "display.h"
#include <SPI.h>

static uint16_t sbuf[SCR_W * STRIP_H];   // the strip being drawn
static int sy0, sy1;                     // rows covered by the current strip

// ---------------------------------------------------------------- panel
static const SPISettings lcdSPI(40000000, MSBFIRST, SPI_MODE0);
static void cmd(uint8_t c) { digitalWrite(PIN_LCD_DC, LOW); SPI.write(c); digitalWrite(PIN_LCD_DC, HIGH); }
static void begin_tx() { SPI.beginTransaction(lcdSPI); digitalWrite(PIN_LCD_CS, LOW); }
static void end_tx() { digitalWrite(PIN_LCD_CS, HIGH); SPI.endTransaction(); }

void lcd_brightness(uint8_t level) { analogWrite(PIN_LCD_BL, level); }
void lcd_flip(bool f) { begin_tx(); cmd(0x36); SPI.write(f ? 0xA0 : 0x60); end_tx(); }

void lcd_begin() {
  pinMode(PIN_LCD_CS, OUTPUT);  digitalWrite(PIN_LCD_CS, HIGH);
  pinMode(PIN_LCD_DC, OUTPUT);  digitalWrite(PIN_LCD_DC, HIGH);
  pinMode(PIN_LCD_RST, OUTPUT);
  pinMode(PIN_LCD_BL, OUTPUT);  digitalWrite(PIN_LCD_BL, LOW);   // dark until the first frame is ready
  SPI.begin(PIN_LCD_SCLK, -1, PIN_LCD_MOSI, -1);
  digitalWrite(PIN_LCD_RST, LOW);  delay(20);
  digitalWrite(PIN_LCD_RST, HIGH); delay(150);
  begin_tx(); cmd(0x01); end_tx(); delay(150);                  // reset
  begin_tx(); cmd(0x11); end_tx(); delay(120);                  // wake
  begin_tx();
  cmd(0x3A); SPI.write(0x55);                                   // 16-bit colour
  cmd(0x36); SPI.write(0x60);                                   // landscape
  cmd(0x21);                                                    // IPS panels need inverted colours
  cmd(0x13);
  cmd(0x29);                                                    // display on
  end_tx();
}

void lcd_frame(void (*scene)()) {
  for (sy0 = 0; sy0 < SCR_H; sy0 += STRIP_H) {
    sy1 = sy0 + STRIP_H;
    scene();
    begin_tx();
    cmd(0x2A); SPI.write16(0);        SPI.write16(SCR_W - 1);
    cmd(0x2B); SPI.write16(35 + sy0); SPI.write16(35 + sy1 - 1);   // panel rows start 35 in
    cmd(0x2C);
    SPI.writePixels(sbuf, sizeof(sbuf));
    end_tx();
  }
}

// Sends pixels straight to the panel, skipping the strip renderer (used for GIF playback)
void lcd_rows(int x, int y, int w, int h, const uint16_t* px) {
  if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > SCR_W || y + h > SCR_H) return;
  begin_tx();
  cmd(0x2A); SPI.write16(x);      SPI.write16(x + w - 1);
  cmd(0x2B); SPI.write16(35 + y); SPI.write16(35 + y + h - 1);
  cmd(0x2C);
  SPI.writePixels(px, w * h * 2);
  end_tx();
}
void lcd_clear(uint16_t c) {
  for (int i = 0; i < SCR_W * STRIP_H; i++) sbuf[i] = c;
  for (int y = 0; y < SCR_H; y += STRIP_H) lcd_rows(0, y, SCR_W, STRIP_H, sbuf);
}

// ---------------------------------------------------------------- colour
uint16_t mix(uint16_t a, uint16_t b, uint8_t t) {
  uint32_t ra = a >> 11, ga = (a >> 5) & 63, ba = a & 31;
  uint32_t rb = b >> 11, gb = (b >> 5) & 63, bb = b & 31;
  uint32_t u = 255 - t;
  return (uint16_t)((((ra * u + rb * t) / 255) << 11) | (((ga * u + gb * t) / 255) << 5) | ((ba * u + bb * t) / 255));
}
static inline uint16_t* at(int x, int y) { return sbuf + (y - sy0) * SCR_W + x; }
static inline bool clip(int& x, int& y, int& w, int& h) {
  if (x < 0) { w += x; x = 0; }
  if (y < sy0) { h -= sy0 - y; y = sy0; }
  if (x + w > SCR_W) w = SCR_W - x;
  if (y + h > sy1) h = sy1 - y;
  return w > 0 && h > 0;
}

// ---------------------------------------------------------------- shapes
int strip_top() { return sy0; }
int strip_bottom() { return sy1; }
void glow(int cx, int cy, int R, uint16_t c, uint8_t alpha) {
  int32_t R2 = R * R;
  for (int j = max(cy - R, sy0); j < min(cy + R, sy1); j++) {
    int32_t dy2 = (j - cy) * (j - cy);
    for (int i = max(cx - R, 0); i < min(cx + R, SCR_W); i++) {
      int32_t d2 = dy2 + (i - cx) * (i - cx);
      if (d2 >= R2) continue;
      int32_t k = R2 - d2;                       // smooth falloff without square roots
      uint8_t a = (uint8_t)((int64_t)alpha * k / R2 * k / R2);
      if (a) { uint16_t* p = at(i, j); *p = mix(*p, c, a); }
    }
  }
}
void fill(int x, int y, int w, int h, uint16_t c) {
  if (!clip(x, y, w, h)) return;
  for (int j = 0; j < h; j++) { uint16_t* p = at(x, y + j); for (int i = 0; i < w; i++) p[i] = c; }
}
void shade(int x, int y, int w, int h, uint16_t c, uint8_t a) {
  if (!clip(x, y, w, h)) return;
  for (int j = 0; j < h; j++) { uint16_t* p = at(x, y + j); for (int i = 0; i < w; i++) p[i] = mix(p[i], c, a); }
}
void vgradient(int x, int y, int w, int h, uint16_t top, uint16_t bot) {
  int y0 = y, h0 = h;
  if (!clip(x, y, w, h)) return;
  for (int j = 0; j < h; j++) {
    uint16_t c = mix(top, bot, h0 > 1 ? (y + j - y0) * 255 / (h0 - 1) : 0);
    uint16_t* p = at(x, y + j);
    for (int i = 0; i < w; i++) p[i] = c;
  }
}

// coverage (0..255) of a pixel at distance d from a circle edge of radius r
static inline uint8_t cover(float d, float r) {
  float v = r + 0.5f - d;
  return v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255);
}
void rrect(int x, int y, int w, int h, int r, uint16_t c, uint8_t a) {
  if (r * 2 > h) r = h / 2;
  if (r * 2 > w) r = w / 2;
  for (int j = max(y, sy0); j < min(y + h, sy1); j++) {
    int dy = j < y + r ? y + r - j : j >= y + h - r ? j - (y + h - r - 1) : 0;
    for (int i = max(x, 0); i < min(x + w, SCR_W); i++) {
      uint8_t cov = 255;
      if (dy) {
        int dx = i < x + r ? x + r - i : i >= x + w - r ? i - (x + w - r - 1) : 0;
        if (dx) cov = cover(sqrtf((dx - 0.5f) * (dx - 0.5f) + (dy - 0.5f) * (dy - 0.5f)), r);
      }
      if (cov) { uint16_t* p = at(i, j); *p = mix(*p, c, cov * a / 255); }
    }
  }
}
void dot(int cx, int cy, int r, uint16_t c, uint8_t a) {
  for (int j = max(cy - r - 1, sy0); j <= min(cy + r + 1, sy1 - 1); j++)
    for (int i = max(cx - r - 1, 0); i <= min(cx + r + 1, SCR_W - 1); i++) {
      uint8_t cov = cover(sqrtf((i - cx) * (i - cx) + (j - cy) * (j - cy)), r);
      if (cov) { uint16_t* p = at(i, j); *p = mix(*p, c, cov * a / 255); }
    }
}
// arc of a ring, angles in turns (0..1) clockwise from 12 o'clock
void ring(int cx, int cy, int r, int t, uint16_t c, float from, float to) {
  for (int j = max(cy - r - 1, sy0); j <= min(cy + r + 1, sy1 - 1); j++)
    for (int i = max(cx - r - 1, 0); i <= min(cx + r + 1, SCR_W - 1); i++) {
      float dx = i - cx, dy = j - cy, d = sqrtf(dx * dx + dy * dy);
      uint8_t cov = min(cover(d, r), (uint8_t)(255 - cover(d, r - t)));
      if (!cov) continue;
      float ang = atan2f(dx, -dy) / 6.2831853f;
      if (ang < 0) ang += 1;
      if (ang < from || ang > to) continue;
      uint16_t* p = at(i, j); *p = mix(*p, c, cov);
    }
}
// image with rounded corners (radius 0 = square)
void image(int x, int y, int w, int h, const uint16_t* px, int r) { image_scaled(x, y, w, h, px, w, h, r); }
void image_scaled(int x, int y, int w, int h, const uint16_t* px, int sw, int sh, int r) {
  for (int j = max(y, sy0); j < min(y + h, sy1); j++) {
    int dy = j < y + r ? y + r - j : j >= y + h - r ? j - (y + h - r - 1) : 0;
    const uint16_t* row = px + ((j - y) * sh / h) * sw;
    for (int i = max(x, 0); i < min(x + w, SCR_W); i++) {
      uint8_t cov = 255;
      if (dy && r) {
        int dx = i < x + r ? x + r - i : i >= x + w - r ? i - (x + w - r - 1) : 0;
        if (dx) cov = cover(sqrtf((dx - 0.5f) * (dx - 0.5f) + (dy - 0.5f) * (dy - 0.5f)), r);
      }
      if (!cov) continue;
      uint16_t s = row[(i - x) * sw / w];
      uint16_t* p = at(i, j);
      *p = cov == 255 ? s : mix(*p, s, cov);
    }
  }
}

// ---------------------------------------------------------------- text
// Reads one UTF-8 character. Anything the font can't show becomes '?'.
static uint16_t next_char(const char*& s, const Font& f) {
  uint8_t c = *s++;
  uint32_t cp = c;
  if (c >= 0xC0) {
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    cp = c & (0x3F >> extra);
    while (extra-- && (*s & 0xC0) == 0x80) cp = (cp << 6) | (*s++ & 0x3F);
  }
  if (cp < f.first || cp > f.last || (cp >= 127 && cp < 160)) cp = f.last >= 127 ? 127 : f.first;   // a small box for letters the font lacks
  return cp;
}
static void glyph_at(int x, int y, const Glyph& g, const Font& f, uint16_t c, int c0, int c1) {
  int gy = y + g.y, gx = x + g.x;
  if (gy >= sy1 || gy + g.h <= sy0) return;
  for (int j = 0; j < g.h; j++) {
    int yy = gy + j;
    if (yy < sy0 || yy >= sy1) continue;
    for (int i = 0; i < g.w; i++) {
      int xx = gx + i;
      if (xx < c0 || xx >= c1 || xx < 0 || xx >= SCR_W) continue;
      uint32_t n = j * g.w + i;
      uint8_t b = pgm_read_byte(f.bits + g.off + n / 2);
      uint8_t a = (n & 1 ? b & 15 : b >> 4) * 17;
      if (a) { uint16_t* p = at(xx, yy); *p = a == 255 ? c : mix(*p, c, a); }
    }
  }
}
int text(int x, int y, const char* s, const Font& f, uint16_t c, int c0, int c1) {
  if (y >= sy1 || y + f.height <= sy0) return x + text_width(s, f);   // not on this strip
  while (*s) {
    Glyph g;
    memcpy_P(&g, &f.g[next_char(s, f) - f.first], sizeof(Glyph));
    if (x + g.x + g.w > c0 && x < c1) glyph_at(x, y, g, f, c, c0, c1);
    x += g.adv;
  }
  return x;
}
int text_width(const char* s, const Font& f) {
  int w = 0;
  while (*s) { Glyph g; memcpy_P(&g, &f.g[next_char(s, f) - f.first], sizeof(Glyph)); w += g.adv; }
  return w;
}
void text_center(int cx, int y, const char* s, const Font& f, uint16_t c) { text(cx - text_width(s, f) / 2, y, s, f, c); }
void text_right(int xr, int y, const char* s, const Font& f, uint16_t c) { text(xr - text_width(s, f), y, s, f, c); }
void text_marquee(int x, int y, int w, const char* s, const Font& f, uint16_t c, uint32_t t) {
  int tw = text_width(s, f);
  if (tw <= w) { text(x, y, s, f, c, x, x + w); return; }
  // pause at the start, then glide left at ~30 px/s, then loop with a gap
  int loop = tw + 40;
  uint32_t cycle = 1500 + loop * 33;
  uint32_t k = t % cycle;
  int off = k < 1500 ? 0 : (k - 1500) / 33;
  text(x - off, y, s, f, c, x, x + w);
  if (off > tw + 40 - w) text(x - off + loop, y, s, f, c, x, x + w);
}
