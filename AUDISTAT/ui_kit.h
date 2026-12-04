// ui_kit.h - pieces shared by the Steam and Spotify screens (colours, themes,
// backgrounds, the clock, the button, pop-up messages).
#pragma once
#include <Arduino.h>
#include "display.h"
#include "settings.h"
#include "steam.h"

static const uint16_t WHITE   = RGB(235, 240, 245);
static const uint16_t DIM     = RGB(140, 152, 164);
static const uint16_t FAINT   = RGB(88, 98, 110);
static const uint16_t C_GAME  = RGB(164, 208, 7);     // in-game green
static const uint16_t C_ON    = RGB(87, 203, 222);    // online blue
static const uint16_t C_AWAY  = RGB(232, 178, 58);    // away amber
static const uint16_t C_OFF   = RGB(120, 128, 138);
static const uint16_t C_BAD   = RGB(232, 92, 92);

struct Theme { uint16_t top, bottom, accent; uint8_t style; };
const Theme& theme();
uint16_t accent();                    // the theme colour (or the album colour, in Spotify mode)
void draw_background();
void draw_background_tinted(uint16_t tint, uint8_t amount);   // the theme, washed with a colour
void clock_text(char* out);           // "9:41 PM" or "21:41"
void spinner(int cx, int cy, int r);
void error_badge(int cx, int cy);     // red circle with "!"
float ease(float t);                  // 0..1, fast start, gentle stop
void draw_toast();                    // the current pop-up message, if any
bool toast_showing();
void toast_dismiss();
void toast_show(const Alert& a);      // a friend pop-up (Steam mode)
void avatar(int x, int y, int size, const Friend& f, int radius);   // picture, or initial while it loads
void show_page_qr(int x, int y, int scale);   // QR code with the address of the settings page

enum { B_NONE, B_SHORT, B_LONG };
int  button();                        // B_SHORT on a tap, B_LONG after holding ~1 s

// each mode's screens
void steam_ui_step(int button_event); // handle the button, timers, pop-ups
void steam_scene();                   // draw (called per strip)
void server_scene();                  // game-server stats (Server Edition)
void server_ui_step(int b);
void music_ui_begin();
bool music_ui_step(int button_event); // true when it already drew the screen itself (GIFs)
void music_scene();
bool music_screen_off();               // the "Nothing" screensaver is on (backlight off)
bool music_saver_showing();
void music_ui_hide();                  // the buttons are covering the screen: stop the GIF
