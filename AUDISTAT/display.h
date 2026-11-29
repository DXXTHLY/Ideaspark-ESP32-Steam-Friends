// display.h - screen driver and drawing toolkit for the 1.9" 170x320 ST7789.
//
// Frames are drawn in horizontal strips: the scene function is called once per
// strip and everything it draws is clipped to that strip, then the strip is
// sent to the panel. That gives flicker-free full-screen redraws using only a
// small slice of RAM.
#pragma once
#include <Arduino.h>
#include "fonts.h"

#define SCR_W   320
#define SCR_H   170
#define STRIP_H 17                       // 10 strips per frame (small buffer leaves memory for Wi-Fi)

// Built-in screen wiring (ESP32 1.9" LCD board)
#define PIN_LCD_MOSI 23
#define PIN_LCD_SCLK 18
#define PIN_LCD_CS   15
#define PIN_LCD_DC   2
#define PIN_LCD_RST  4
#define PIN_LCD_BL   32

void     lcd_begin();
void     lcd_brightness(uint8_t level);   // 0..255
void     lcd_flip(bool upside_down);
void     lcd_frame(void (*scene)());      // draw scene() strip by strip and show it
void     lcd_rows(int x, int y, int w, int h, const uint16_t* px);   // straight to the panel
void     lcd_clear(uint16_t c);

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
void image_scaled(int x, int y, int w, int h, const uint16_t* px, int sw, int sh, int radius);

// Text. y is the top of the line. Returns the x after the last character.
int  text(int x, int y, const char* s, const Font& f, uint16_t c, int clip0 = 0, int clip1 = SCR_W);
int  text_width(const char* s, const Font& f);
void text_center(int cx, int y, const char* s, const Font& f, uint16_t c);
void text_right(int xr, int y, const char* s, const Font& f, uint16_t c);
// Scrolls text sideways inside [x, x+w) when it doesn't fit.
void text_marquee(int x, int y, int w, const char* s, const Font& f, uint16_t c, uint32_t t);
