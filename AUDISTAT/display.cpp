// display.cpp - ST7789 driver + strip renderer + drawing toolkit.
#include "display.h"
#include "settings.h"
#include <SPI.h>
#include <driver/gpio.h>

static uint16_t sbuf[SCR_W * STRIP_H];   // the strip being drawn
static int sy0, sy1;                     // rows covered by the current strip

// ---------------------------------------------------------------- panel
uint8_t lcd_kind = LCD_19;
int AREA_H = 170;
int LCD_H = 170;
static int area_y = 35;                  // panel row where the 320x170 area starts
static void (*bar_top)();
static void (*bar_bot)();
static bool chip_ili = true;             // 2.8" screens come with an ILI9341 or an ST7789 chip

// The 1.9" board's screen is wired on the board itself and copes with 40 MHz.
// A 2.8" screen on jumper wires garbles at that speed, so it gets 20 MHz.
static SPISettings lcdSPI(40000000, MSBFIRST, SPI_MODE0);
static void cmd(uint8_t c) { digitalWrite(PIN_LCD_DC, LOW); SPI.write(c); digitalWrite(PIN_LCD_DC, HIGH); }
static void begin_tx() { SPI.beginTransaction(lcdSPI); digitalWrite(PIN_LCD_CS, LOW); }
static void end_tx() { digitalWrite(PIN_LCD_CS, HIGH); SPI.endTransaction(); }

const char* lcd_name() {
  if (lcd_kind != LCD_28) return "1.9\" screen (ST7789)";
  return chip_ili ? "2.8\" touch screen (ILI9341)" : "2.8\" touch screen (ST7789)";
}

void lcd_brightness(uint8_t level) { analogWrite(PIN_LCD_BL, level); }
void lcd_flip(bool f) {
  begin_tx(); cmd(0x36);
  if (lcd_kind == LCD_28) {
    uint8_t m = chip_ili ? (f ? 0xE8 : 0x28) : (f ? 0x60 : 0xA0);   // landscape (ILI9341 wants BGR)
    if (cfg.lcd_fix & 2) m ^= 0x08;                                   // red and blue swapped
    if (cfg.lcd_fix & 4) m ^= 0x80;                                   // picture mirrored
    SPI.write(m);
  }
  else SPI.write(f ? 0xA0 : 0x60);
  end_tx();
}

// The 2.8" screen answers "ILI9341" when asked who it is. The 1.9" board has no
// wire to answer on, so if nobody answers it's the 1.9" one.
static uint8_t read_reg(uint8_t reg, uint8_t index) {
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_LCD_CS, LOW);
  cmd(0xD9); SPI.write(0x10 + index);
  cmd(reg);
  uint8_t v = SPI.transfer(0);
  digitalWrite(PIN_LCD_CS, HIGH);
  SPI.endTransaction();
  return v;
}
// Asking the screen who it is. The 1.9" board has no wire to answer on, so it reads
// all FFs. A 2.8" screen answers: an ILI9341 says "93 41", an ST7789 says something else.
static uint8_t who_is_there() {
  uint8_t a = read_reg(0xD3, 2), b = read_reg(0xD3, 3);
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_LCD_CS, LOW);
  cmd(0x04);                                                    // display ID: every screen chip has this one
  uint8_t id[4];
  for (auto& v : id) v = SPI.transfer(0);
  digitalWrite(PIN_LCD_CS, HIGH);
  SPI.endTransaction();
  Serial.printf("[screen] asked who it is: %02X %02X / %02X %02X %02X %02X\n", a, b, id[0], id[1], id[2], id[3]);
  if (a == 0x93 && b == 0x41) return 2;
  bool answered = false;
  for (uint8_t v : { a, b, id[0], id[1], id[2] }) if (v != 0xFF && v != 0x00) answered = true;
  return answered ? 1 : 0;
}

static void init_st7789(bool invert = true) {
  begin_tx(); cmd(0x01); end_tx(); delay(150);                  // reset
  begin_tx(); cmd(0x11); end_tx(); delay(120);                  // wake
  begin_tx();
  cmd(0x3A); SPI.write(0x55);                                   // 16-bit colour
  cmd(0x36); SPI.write(0x60);                                   // landscape
  cmd(invert ? 0x21 : 0x20);                                    // the 1.9" IPS panel needs inverted colours
  cmd(0x13);
  cmd(0x29);                                                    // display on
  end_tx();
}

static void init_ili9341() {
  static const uint8_t INIT[] = {                               // command, number of values, values
    0xEF, 3, 0x03, 0x80, 0x02,   0xCF, 3, 0x00, 0xC1, 0x30,   0xED, 4, 0x64, 0x03, 0x12, 0x81,
    0xE8, 3, 0x85, 0x00, 0x78,   0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,   0xF7, 1, 0x20,
    0xEA, 2, 0x00, 0x00,   0xC0, 1, 0x23,   0xC1, 1, 0x10,   0xC5, 2, 0x3E, 0x28,   0xC7, 1, 0x86,
    0x36, 1, 0x28,   0x37, 1, 0x00,   0x3A, 1, 0x55,   0xB1, 2, 0x00, 0x18,   0xB6, 3, 0x08, 0x82, 0x27,
    0xF2, 1, 0x00,   0x26, 1, 0x01,
    0xE0, 15, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1, 0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,
    0xE1, 15, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1, 0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,
  };
  begin_tx(); cmd(0x01); end_tx(); delay(150);
  begin_tx();
  for (size_t i = 0; i < sizeof(INIT); ) {
    cmd(INIT[i]);
    uint8_t n = INIT[i + 1];
    for (uint8_t k = 0; k < n; k++) SPI.write(INIT[i + 2 + k]);
    i += 2 + n;
  }
  cmd(0x11);
  end_tx(); delay(120);
  begin_tx();
  cmd(cfg.lcd_fix & 1 ? 0x21 : 0x20);                           // some 2.8" IPS screens need inverted colours
  cmd(0x29);
  end_tx();
}

void lcd_begin() {
  pinMode(PIN_LCD_CS, OUTPUT);  digitalWrite(PIN_LCD_CS, HIGH);
  pinMode(PIN_LCD_DC, OUTPUT);  digitalWrite(PIN_LCD_DC, HIGH);
  pinMode(PIN_LCD_RST, OUTPUT);
  pinMode(PIN_LCD_BL, OUTPUT);  digitalWrite(PIN_LCD_BL, LOW);   // dark until the first frame is ready
  pinMode(PIN_LCD_MISO, INPUT_PULLUP);
  SPI.begin(PIN_LCD_SCLK, PIN_LCD_MISO, PIN_LCD_MOSI, -1);
  Serial.println("[screen] wires set up");
  digitalWrite(PIN_LCD_RST, LOW);  delay(20);
  digitalWrite(PIN_LCD_RST, HIGH); delay(150);

  uint8_t want = cfg.lcd_type != LCD_AUTO ? cfg.lcd_type : SCREEN_TYPE;
  uint8_t found = who_is_there();                               // always ask, so the log shows if the wires work
  lcd_kind = want == LCD_28 ? LCD_28 : want == LCD_19 ? LCD_19 : found ? LCD_28 : LCD_19;
  chip_ili = found == 2;
  Serial.printf("[screen] using the %s\n", lcd_name());
  if (lcd_kind == LCD_28) {
    pinMode(PIN_TOUCH_CS, OUTPUT); digitalWrite(PIN_TOUCH_CS, HIGH);
    lcdSPI = SPISettings(20000000, MSBFIRST, SPI_MODE0);
    gpio_set_drive_capability((gpio_num_t)PIN_LCD_BL, GPIO_DRIVE_CAP_3);   // strongest output, the backlight is on a long wire
    LCD_H = 240; area_y = BAR_TOP;
    if (chip_ili) init_ili9341();
    else init_st7789(cfg.lcd_fix & 1);                          // these 2.8" panels don't want inverted colours
    lcd_flip(cfg.flip);
    Serial.println("[screen] 2.8\" screen started");
  } else {
    LCD_H = SCR_H; area_y = 35;                                 // this panel's rows start 35 in
    init_st7789();
  }
}

// draws scene() for h rows, sending them to the panel from row y0
static void draw_rows(void (*scene)(), int y0, int h) {
  for (sy0 = 0; sy0 < h; sy0 += STRIP_H) {
    sy1 = min(sy0 + STRIP_H, h);
    if (scene) scene(); else for (int i = 0; i < SCR_W * (sy1 - sy0); i++) sbuf[i] = 0;
    begin_tx();
    cmd(0x2A); SPI.write16(0);        SPI.write16(SCR_W - 1);
    cmd(0x2B); SPI.write16(y0 + sy0); SPI.write16(y0 + sy1 - 1);
    cmd(0x2C);
    SPI.writePixels(sbuf, SCR_W * (sy1 - sy0) * 2);
    end_tx();
  }
}
void lcd_bars(void (*top)(), void (*bottom)()) { bar_top = top; bar_bot = bottom; }
void lcd_area(bool full) {
  if (lcd_kind != LCD_28) return;
  AREA_H = full ? 240 : 170;
  area_y = full ? 0 : BAR_TOP;
}
void lcd_frame(void (*scene)()) {
  if (lcd_kind == LCD_28 && AREA_H == 240) draw_rows(scene, 0, 240);
  else if (lcd_kind == LCD_28) {
    draw_rows(bar_top, 0, BAR_TOP);
    draw_rows(scene, BAR_TOP, SCR_H);
    draw_rows(bar_bot, BAR_TOP + SCR_H, BAR_BOT);
  } else draw_rows(scene, area_y, SCR_H);
}
void lcd_frame_full(void (*scene)()) {
  if (lcd_kind == LCD_28) draw_rows(scene, 0, LCD_H);
  else draw_rows(scene, area_y, SCR_H);
}

// Sends pixels straight to the panel, skipping the strip renderer (used for GIF playback)
void lcd_rows(int x, int y, int w, int h, const uint16_t* px) {
  if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > SCR_W || y + h > SCR_H) return;
  begin_tx();
  cmd(0x2A); SPI.write16(x);          SPI.write16(x + w - 1);
  cmd(0x2B); SPI.write16(area_y + y); SPI.write16(area_y + y + h - 1);
  cmd(0x2C);
  SPI.writePixels(px, w * h * 2);
  end_tx();
}
void lcd_rows_full(int x, int y, int w, int h, const uint16_t* px) {
  if (lcd_kind != LCD_28) { lcd_rows(x, y, w, h, px); return; }
  if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > SCR_W || y + h > LCD_H) return;
  begin_tx();
  cmd(0x2A); SPI.write16(x); SPI.write16(x + w - 1);
  cmd(0x2B); SPI.write16(y); SPI.write16(y + h - 1);
  cmd(0x2C);
  SPI.writePixels(px, w * h * 2);
  end_tx();
}
void lcd_clear(uint16_t c) {
  for (int i = 0; i < SCR_W * STRIP_H; i++) sbuf[i] = c;
  int top = lcd_kind == LCD_28 ? 0 : area_y;
  for (int y = 0; y < LCD_H; y += STRIP_H) {
    int h = min(STRIP_H, LCD_H - y);
    begin_tx();
    cmd(0x2A); SPI.write16(0);       SPI.write16(SCR_W - 1);
    cmd(0x2B); SPI.write16(top + y); SPI.write16(top + y + h - 1);
    cmd(0x2C);
    SPI.writePixels(sbuf, SCR_W * h * 2);
    end_tx();
  }
}

// ---------------------------------------------------------------- touch (XPT2046)
static const SPISettings touchSPI(2500000, MSBFIRST, SPI_MODE0);
static uint16_t touch_cmd(uint8_t c) {
  SPI.transfer(c);
  uint16_t hi = SPI.transfer(0), lo = SPI.transfer(0);
  return ((hi << 8) | lo) >> 3;
}
bool touch_raw(int& rx, int& ry) {
  if (lcd_kind != LCD_28) return false;
  SPI.beginTransaction(touchSPI);
  digitalWrite(PIN_TOUCH_CS, LOW);
  int z1 = touch_cmd(0xB1), z2 = touch_cmd(0xC1);
  bool down = z1 > 50 && z2 < 4050 && z1 + 4095 - z2 > 250;     // pressed (a light touch is enough) and a chip is there
  if (down) {
    touch_cmd(0x91);                                            // the first reading after switching is noisy
    int xs[4], ys[4];
    for (int i = 0; i < 4; i++) { xs[i] = touch_cmd(0x91); ys[i] = touch_cmd(0xD1); }
    int xlo = 4095, xhi = 0, ylo = 4095, yhi = 0, x = 0, y = 0;
    for (int i = 0; i < 4; i++) {
      xlo = min(xlo, xs[i]); xhi = max(xhi, xs[i]); x += xs[i];
      ylo = min(ylo, ys[i]); yhi = max(yhi, ys[i]); y += ys[i];
    }
    rx = x / 4; ry = y / 4;
    // a real finger gives steady readings away from the very ends; noise jumps all over
    down = xhi - xlo < 200 && yhi - ylo < 200 && rx > 60 && rx < 4040 && ry > 60 && ry < 4040;
  }
  touch_cmd(0x90);                                              // back to sleep, ready for the next press
  digitalWrite(PIN_TOUCH_CS, HIGH);
  SPI.endTransaction();
  static uint8_t streak;                                        // and it has to say "pressed" twice in a row
  streak = down ? min(streak + 1, 2) : 0;
  return streak >= 2;
}
bool touch_read(int& x, int& y) {
  int rx, ry;
  if (!cfg.tc_ok || !touch_raw(rx, ry)) return false;
  int a = cfg.tc_swap ? ry : rx, b = cfg.tc_swap ? rx : ry;
  if (cfg.tc[1] == cfg.tc[0] || cfg.tc[3] == cfg.tc[2]) return false;
  x = 20 + (a - cfg.tc[0]) * 280 / (cfg.tc[1] - cfg.tc[0]);
  y = 20 + (b - cfg.tc[2]) * 200 / (cfg.tc[3] - cfg.tc[2]);
  if (cfg.tc_flip != cfg.flip) { x = SCR_W - 1 - x; y = 239 - y; }  // screen turned since calibrating
  x = constrain(x, 0, SCR_W - 1);
  y = constrain(y, 0, 239);
  return true;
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
// filled triangle (no smoothing, used for icons)
void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
  int ymin = max(min(y0, min(y1, y2)), sy0), ymax = min(max(y0, max(y1, y2)), sy1 - 1);
  for (int y = ymin; y <= ymax; y++) {
    float yc = y + 0.5f, xa = 1e9f, xb = -1e9f;
    const int P[3][2] = { { x0, y0 }, { x1, y1 }, { x2, y2 } };
    for (int e = 0; e < 3; e++) {
      float ax = P[e][0], ay = P[e][1], bx = P[(e + 1) % 3][0], by = P[(e + 1) % 3][1];
      if ((yc < ay) == (yc < by)) continue;                       // this edge doesn't cross the row
      float x = ax + (yc - ay) * (bx - ax) / (by - ay);
      xa = min(xa, x); xb = max(xb, x);
    }
    int i0 = max(0, (int)lroundf(xa)), i1 = min(SCR_W, (int)lroundf(xb));
    for (int i = i0; i < i1; i++) *at(i, y) = c;
  }
}
void image_part(int x, int y, int w, int h, const uint16_t* px, int first, int n, int r) {
  int j0 = max(y + first, sy0), j1 = min(min(y + first + n, y + h), sy1);
  for (int j = j0; j < j1; j++) {
    int dy = j < y + r ? y + r - j : j >= y + h - r ? j - (y + h - r - 1) : 0;
    const uint16_t* row = px + (j - y - first) * w;
    for (int i = max(x, 0); i < min(x + w, SCR_W); i++) {
      uint8_t cov = 255;
      if (dy && r) {
        int dx = i < x + r ? x + r - i : i >= x + w - r ? i - (x + w - r - 1) : 0;
        if (dx) cov = cover(sqrtf((dx - 0.5f) * (dx - 0.5f) + (dy - 0.5f) * (dy - 0.5f)), r);
      }
      if (!cov) continue;
      uint16_t* p = at(i, j);
      *p = cov == 255 ? row[i - x] : mix(*p, row[i - x], cov);
    }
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
