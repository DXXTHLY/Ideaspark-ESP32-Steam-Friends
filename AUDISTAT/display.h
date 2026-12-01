// display.h - screen drivers and drawing toolkit.
//
// Two screens are supported, and the right one is found at start-up:
//   the ESP32 board with the built-in 1.9" 170x320 screen (ST7789), and
//   a plain ESP32 wired to a 2.8" 240x320 touch screen (ILI9341 + XPT2046),
//   the kind sold as "TPM408-2.8", MSP2807 and similar.
//
// The Steam and Spotify screens are 320x170. On the 2.8" screen they sit in the
// middle, with a status bar above and a hint bar below.
//
// Frames are drawn in horizontal strips: the scene function is called once per
// strip and everything it draws is clipped to that strip, then the strip is
// sent to the panel. That gives flicker-free full-screen redraws using only a
// small slice of RAM.
#pragma once
#include <Arduino.h>
#include "fonts.h"

#define SCR_W   320
extern int AREA_H;                       // height of the Steam / Spotify area: 170, or 240 when it fills the 2.8" screen
#define SCR_H   AREA_H
#define STRIP_H 17                       // 10 strips per frame (small buffer leaves memory for Wi-Fi)
#define BAR_TOP 34                       // 2.8" screen: status bar above that area...
#define BAR_BOT 36                       // ...and hint bar below it (34 + 170 + 36 = 240)

// Wiring. The 1.9" board has these built in; wire the 2.8" screen the same way.
#define PIN_LCD_MOSI 23
#define PIN_LCD_SCLK 18
#define PIN_LCD_MISO 19                  // 2.8" only (SDO): used to recognise the screen and for touch
#define PIN_LCD_CS   15
#define PIN_LCD_DC   2
#define PIN_LCD_RST  4
#define PIN_LCD_BL   32
#define PIN_TOUCH_CS 21                  // 2.8" only (T_CS)

enum LcdKind : uint8_t { LCD_AUTO, LCD_19, LCD_28 };

// Which screen: LCD_AUTO finds it by itself. If that ever guesses wrong,
// put LCD_19 or LCD_28 here (the settings page has the same option).
#define SCREEN_TYPE LCD_AUTO
extern uint8_t lcd_kind;                 // LCD_19 or LCD_28 after lcd_begin()
extern int     LCD_H;                    // full screen height: 170 or 240
inline bool    has_touch() { return lcd_kind == LCD_28; }
const char*    lcd_name();

void     lcd_begin();
void     lcd_brightness(uint8_t level);   // 0..255
void     lcd_flip(bool upside_down);
void     lcd_frame(void (*scene)());      // draw scene() strip by strip and show it (320x170 area)
void     lcd_frame_full(void (*scene)()); // the same for the whole screen (320 x LCD_H)
void     lcd_bars(void (*top)(), void (*bottom)());   // 2.8": what lcd_frame() draws above and below
void     lcd_area(bool full);             // 2.8": the next frames fill the whole screen (true) or sit between the bars
void     lcd_rows(int x, int y, int w, int h, const uint16_t* px);   // straight to the 320x170 area
void     lcd_rows_full(int x, int y, int w, int h, const uint16_t* px);   // straight to the whole screen
void     lcd_clear(uint16_t c);

// Touch (2.8" screen). Coordinates are for the whole screen, 320 x 240.
bool     touch_raw(int& rx, int& ry);     // pressed? and the raw readings
bool     touch_read(int& x, int& y);      // pressed? and where (needs the calibration)

// Colours are RGB565
constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
uint16_t mix(uint16_t a, uint16_t b, uint8_t t);          // t=0 -> a, t=255 -> b

// Drawing (all coordinates are full-screen; clipping is automatic)
int  strip_top();                         // rows being drawn right now: [strip_top, strip_bottom)
int  strip_bottom();
void fill(int x, int y, int w, int h, uint16_t c);
void glow(int cx, int cy, int radius, uint16_t c, uint8_t alpha);   // soft light, fades to nothing
void shade(int x, int y, int w, int h, uint16_t c, uint8_t alpha);
void vgradient(int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void rrect(int x, int y, int w, int h, int r, uint16_t c, uint8_t alpha = 255);
void dot(int cx, int cy, int r, uint16_t c, uint8_t alpha = 255);
void ring(int cx, int cy, int r, int thick, uint16_t c, float from, float to);
void image(int x, int y, int w, int h, const uint16_t* px, int radius);
void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c);
// rows [first, first+n) of a w x h picture placed at x, y; px holds just those rows
void image_part(int x, int y, int w, int h, const uint16_t* px, int first, int n, int radius);
void image_scaled(int x, int y, int w, int h, const uint16_t* px, int sw, int sh, int radius);

// Text. y is the top of the line. Returns the x after the last character.
int  text(int x, int y, const char* s, const Font& f, uint16_t c, int clip0 = 0, int clip1 = SCR_W);
int  text_width(const char* s, const Font& f);
void text_center(int cx, int y, const char* s, const Font& f, uint16_t c);
void text_right(int xr, int y, const char* s, const Font& f, uint16_t c);
// Scrolls text sideways inside [x, x+w) when it doesn't fit.
void text_marquee(int x, int y, int w, const char* s, const Font& f, uint16_t c, uint32_t t);
