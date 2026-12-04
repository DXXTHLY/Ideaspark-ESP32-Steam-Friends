// ui.cpp - the shared screens (splash, setup, connecting), themes and
// backgrounds, pop-up messages and the BOOT button. The Steam screens are in
// ui_steam.cpp and the Spotify ones in ui_music.cpp.
#include "ui.h"
#include "ui_kit.h"
#include "steam.h"
#include "spotify.h"
#include "net.h"
#include "portal.h"
#include "qr.h"
#include "deck.h"
#include "gameserver.h"
#include "keys.h"
#include "upgrade.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <TJpg_Decoder.h>
#include <time.h>

static const Theme THEMES[] = {
  { RGB(30, 45, 64),  RGB(8, 12, 18),  RGB(102, 192, 244), 1 },   // Steam
  { RGB(26, 22, 48),  RGB(5, 5, 12),   RGB(160, 140, 255), 1 },   // Midnight
  { RGB(52, 18, 74),  RGB(10, 3, 24),  RGB(255, 94, 180),  2 },   // Synthwave
  { RGB(10, 58, 72),  RGB(3, 14, 22),  RGB(80, 224, 200),  1 },   // Ocean
  { RGB(70, 26, 10),  RGB(14, 5, 3),   RGB(255, 150, 60),  1 },   // Ember
  { RGB(44, 44, 48),  RGB(10, 10, 12), RGB(225, 225, 230), 0 },   // Mono
  { RGB(30, 45, 64),  RGB(8, 12, 18),  RGB(102, 192, 244), 3 },   // My picture
};
const Theme& theme() { return THEMES[cfg.theme < 7 ? cfg.theme : 0]; }
static bool album_tint() { return running_mode == MODE_SPOTIFY && cfg.sp_colors && sp_have_accent; }
uint16_t accent() { return album_tint() ? sp_accent : theme().accent; }

// ---------------------------------------------------------------- custom background picture
#define BG_W 160
#define BG_H 85
static uint16_t* bg;                     // half-size copy, smoothly enlarged when drawn
static int crop_x, crop_y, crop_w, crop_h;

static bool bg_block(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* px) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      int tx = (x + i - crop_x) * BG_W / crop_w, ty = (y + j - crop_y) * BG_H / crop_h;
      if (tx >= 0 && ty >= 0 && tx < BG_W && ty < BG_H) bg[ty * BG_W + tx] = px[j * w + i];
    }
  return true;
}
static void bg_load() {
  if (cfg.theme != 6 || !LittleFS.exists("/bg.jpg")) { free(bg); bg = nullptr; return; }
  if (!bg) bg = (uint16_t*)malloc(BG_W * BG_H * 2);
  if (!bg) return;
  memset(bg, 0, BG_W * BG_H * 2);
  jpeg_lock();
  uint16_t w = 0, h = 0;
  TJpgDec.getFsJpgSize(&w, &h, "/bg.jpg", LittleFS);
  uint8_t scale = 1;                     // shrink big photos while decoding
  while (scale < 8 && w / (scale * 2) >= BG_W && h / (scale * 2) >= BG_H) scale *= 2;
  int sw = w / scale, sh = h / scale;
  if (sw * BG_H > sh * BG_W) { crop_h = sh; crop_w = sh * BG_W / BG_H; crop_x = (sw - crop_w) / 2; crop_y = 0; }
  else { crop_w = sw; crop_h = sw * BG_H / BG_W; crop_x = 0; crop_y = (sh - crop_h) / 2; }
  if (crop_w > 0 && crop_h > 0) {
    TJpgDec.setJpgScale(scale);
    TJpgDec.setCallback(bg_block);
    TJpgDec.drawFsJpg(0, 0, "/bg.jpg", LittleFS);
    TJpgDec.setJpgScale(1);
  }
  jpeg_unlock();
}

// ---------------------------------------------------------------- background
void draw_background() {
  const Theme& t = theme();
  if (album_tint() && t.style != 3) { draw_background_tinted(sp_accent, 70); return; }
  if (t.style == 3 && bg) {                               // the user's picture
    static uint16_t line[SCR_W];
    for (int y = strip_top(); y < strip_bottom(); y++) {    // only the rows being drawn now
      int fy = y * (BG_H - 1) * 256 / (SCR_H - 1), y0 = fy >> 8, wy = fy & 255, y1 = min(y0 + 1, BG_H - 1);
      for (int x = 0; x < SCR_W; x++) {
        int fx = x * (BG_W - 1) * 256 / (SCR_W - 1), x0 = fx >> 8, wx = fx & 255, x1 = min(x0 + 1, BG_W - 1);
        uint16_t a = mix(bg[y0 * BG_W + x0], bg[y0 * BG_W + x1], wx);
        uint16_t b = mix(bg[y1 * BG_W + x0], bg[y1 * BG_W + x1], wx);
        line[x] = mix(mix(a, b, wy), 0, cfg.bg_dim);
      }
      image(0, y, SCR_W, 1, line, 0);
    }
    return;
  }
  vgradient(0, 0, SCR_W, SCR_H, t.top, t.bottom);
  if (t.style == 1) {                                     // soft glow in the top left corner
    glow(30, 0, 170, t.accent, 46);
  } else if (t.style == 2) {                              // retro horizon grid
    for (int k = 0; k < 6; k++) { int y = 118 + k * k * 2 + k * 3; shade(0, y, SCR_W, 1, t.accent, 18 + k * 7); }
    for (int k = -9; k <= 9; k++)
      for (int y = 118; y < SCR_H; y++) {
        int x = 160 + k * (y - 104) * 2;
        if (x >= 0 && x < SCR_W) shade(x, y, 1, 1, t.accent, 26);
      }
  }
}

// the theme's gradient, washed with a colour (used for album colours)
void draw_background_tinted(uint16_t tint, uint8_t amount) {
  const Theme& t = theme();
  vgradient(0, 0, SCR_W, SCR_H, mix(t.top, tint, amount), mix(t.bottom, tint, amount / 4));
  glow(30, 0, 180, tint, 50);
  glow(300, 170, 150, tint, 22);
}

// ---------------------------------------------------------------- small helpers
void clock_text(char* out) {
  time_t now = time(nullptr);
  if (now < 1700000000) { strcpy(out, "--:--"); return; }
  struct tm tm;
  localtime_r(&now, &tm);
  if (cfg.h24) sprintf(out, "%02d:%02d", tm.tm_hour, tm.tm_min);
  else sprintf(out, "%d:%02d %s", tm.tm_hour % 12 ? tm.tm_hour % 12 : 12, tm.tm_min, tm.tm_hour < 12 ? "AM" : "PM");
}
void error_badge(int cx, int cy) {
  dot(cx, cy, 18, C_BAD, 60); dot(cx, cy, 12, C_BAD);
  text_center(cx, cy - F_BODY.height / 2, "!", F_BODY, WHITE);
}
void spinner(int cx, int cy, int r) {
  float t = (millis() % 1100) / 1100.0f;
  ring(cx, cy, r, 4, RGB(40, 50, 62), 0, 1);
  float a = t, b = t + 0.28f;
  if (b <= 1) ring(cx, cy, r, 4, accent(), a, b);
  else { ring(cx, cy, r, 4, accent(), a, 1); ring(cx, cy, r, 4, accent(), 0, b - 1); }
}
// ---------------------------------------------------------------- button
static uint32_t btn_down_at;
static bool btn_was_down, btn_long_fired;
RTC_DATA_ATTR static bool force_setup;          // survives a restart

int button() {
  bool down = digitalRead(PIN_BUTTON) == LOW;
  uint32_t now = millis();
  int ev = B_NONE;
  if (down && !btn_was_down) { btn_down_at = now; btn_long_fired = false; }
  if (down && !btn_long_fired && now - btn_down_at > 900) { btn_long_fired = true; ev = B_LONG; }
  if (down && now - btn_down_at > 5000) {               // held 5 s: back to setup
    ui_info("SETUP MODE", "Restarting into setup...", "Release the button");
    force_setup = true;
    restart_at = millis() + 1200;
  }
  if (!down && btn_was_down && !btn_long_fired && now - btn_down_at > 30) ev = B_SHORT;
  btn_was_down = down;
  return ev;
}

// ---------------------------------------------------------------- brightness
static uint8_t cur_bright;
static uint8_t bright_target() {          // the brightness setting, dimmed at night if that's switched on
  uint8_t target = cfg.bright;
  time_t now = time(nullptr);
  if (cfg.night && now > 1700000000) {
    struct tm tm; localtime_r(&now, &tm);
    bool night = cfg.night_from > cfg.night_to ? (tm.tm_hour >= cfg.night_from || tm.tm_hour < cfg.night_to)
                                               : (tm.tm_hour >= cfg.night_from && tm.tm_hour < cfg.night_to);
    if (night) target = max(8, cfg.bright / 6);
  }
  return target;
}
static void update_brightness() {
  bool off = (running_mode == MODE_SPOTIFY || running_mode == MODE_NONE) && music_screen_off() && !deck_showing();
  if (off) { if (cur_bright) { cur_bright = cur_bright > 12 ? cur_bright - 12 : 0; lcd_brightness(cur_bright); } return; }
  uint8_t target = bright_target();
  if (cur_bright != target) { cur_bright += cur_bright < target ? 1 : -1; lcd_brightness(cur_bright); }
}

// ---------------------------------------------------------------- 2.8" screen: bars around the 320x170 area
static bool in_setup, bars_live, big_qr;   // bars_live: started up, so the status bar can show Bluetooth; big_qr: setup shows only the QR code
static bool dark_screen() { return (running_mode == MODE_SPOTIFY || running_mode == MODE_NONE) && music_saver_showing() && !in_setup; }
static void bar_back(bool top) {
  if (in_setup && big_qr) { fill(0, 0, SCR_W, LCD_H, WHITE); return; }
  const Theme& t = theme();
  uint16_t c = dark_screen() ? 0 : top ? t.top : t.bottom;
  if (album_tint() && !dark_screen() && t.style != 3) c = top ? mix(t.top, sp_accent, 70) : mix(t.bottom, sp_accent, 17);
  if (t.style == 3 && !dark_screen()) c = mix(RGB(10, 10, 12), 0, cfg.bg_dim);
  fill(0, 0, SCR_W, LCD_H, c);
}
static void bar_top() {
  bar_back(true);
  if (in_setup || !bars_live || !buttons_on()) return;
  const char* bt = keys_connected() ? "Buttons connected" : "Pair: " KEYS_NAME;
  uint16_t c = keys_connected() ? C_GAME : FAINT;
  dot(16, 17, 3, c);
  text(26, 9, bt, F_SMALL, c);
}
static void bar_bottom() {
  bar_back(false);
  if ((!in_setup && (!bars_live || !buttons_on())) || (in_setup && big_qr)) return;
  const char* hint = in_setup ? "Tap the screen for a bigger code" : "Tap anywhere for your buttons";
  text_center(SCR_W / 2, 10, hint, F_SMALL, dark_screen() ? RGB(40, 44, 50) : FAINT);
}

// ---------------------------------------------------------------- 2.8" screen: touch calibration
static int cal_step, cal_prog, cal_done;
static const int CAL[3][2] = { { 20, 20 }, { 300, 20 }, { 20, 220 } };
static const int CAL_HOLD = 20;          // readings needed for one dot
static void scene_cal() {
  // your finger covers the dot, so all the feedback is in the middle of the screen
  fill(0, 0, SCR_W, LCD_H, cal_done ? RGB(20, 110, 50) : RGB(10, 12, 16));
  if (cal_done) {
    text_center(160, 96, "Got it!", F_TITLE, WHITE);
    text_center(160, 128, cal_step < 2 ? "Let go, then press the next dot" : "Let go", F_SMALL, WHITE);
  } else {
    text_center(160, 84, "Touch setup", F_TITLE, WHITE);
    text_center(160, 116, "Press and hold the dot", F_SMALL, DIM);
    char n[16]; snprintf(n, sizeof(n), "%d of 3", cal_step + 1);
    text_center(160, 134, n, F_SMALL, FAINT);
    rrect(90, 160, 140, 10, 5, RGB(40, 46, 56));                // fills up while you hold
    if (cal_prog) rrect(90, 160, max(10, 140 * cal_prog / CAL_HOLD), 10, 5, C_GAME);
  }
  int x = CAL[cal_step][0], y = CAL[cal_step][1];
  ring(x, y, 12, 2, cal_done ? WHITE : C_ON, 0, 1);
  fill(x - 16, y, 33, 1, WHITE); fill(x, y - 16, 1, 33, WHITE);
  dot(x, y, 4, cal_done ? WHITE : C_ON);
}
static void touch_calibrate() {
  int raw[3][2];
  lcd_brightness(255);
  for (;;) {
    for (cal_step = 0; cal_step < 3; cal_step++) {
      cal_done = 0; cal_prog = 0;
      lcd_frame_full(scene_cal);
      int rx, ry; long sx = 0, sy = 0;
      while (touch_raw(rx, ry)) delay(10);                      // let go first
      while (cal_prog < CAL_HOLD) {
        if (touch_raw(rx, ry)) { sx += rx; sy += ry; cal_prog++; }
        else if (cal_prog) { cal_prog = 0; sx = sy = 0; lcd_frame_full(scene_cal); }
        if (cal_prog && cal_prog % 4 == 0) lcd_frame_full(scene_cal);
        delay(15);
      }
      raw[cal_step][0] = sx / CAL_HOLD; raw[cal_step][1] = sy / CAL_HOLD;
      cal_done = 1;
      lcd_frame_full(scene_cal);
      while (touch_raw(rx, ry)) delay(10);
      delay(300);
    }
    // the first two dots are side by side: whichever reading changed most is left-right
    bool swap = abs(raw[1][1] - raw[0][1]) > abs(raw[1][0] - raw[0][0]);
    int a = swap ? 1 : 0, b = swap ? 0 : 1;
    cfg.tc[0] = raw[0][a]; cfg.tc[1] = raw[1][a];
    cfg.tc[2] = raw[0][b]; cfg.tc[3] = raw[2][b];
    if (abs(cfg.tc[1] - cfg.tc[0]) > 400 && abs(cfg.tc[3] - cfg.tc[2]) > 400) {
      cfg.tc_swap = swap; cfg.tc_flip = cfg.flip; cfg.tc_ok = true;
      cfg_save_touch();
      return;
    }
  }
}

void ui_begin() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  lcd_flip(cfg.flip);
  bg_load();
  lcd_bars(bar_top, bar_bottom);
}
void ui_touch_setup() {
  if (!has_touch()) return;
  int rx, ry;
  if (!cfg.tc_ok || touch_raw(rx, ry)) touch_calibrate();        // first time, or a finger on the screen while it starts
}

// ---------------------------------------------------------------- splash
static uint32_t anim_t0;
static void scene_splash() {
  draw_background();
  float t = min(1.0f, (millis() - anim_t0) / 900.0f);
  int r = 26;
  ring(160, 58, r, 5, accent(), 0, t);
  dot(160, 58, 9, WHITE, (uint8_t)(255 * t));
  text_center(160, 92, "AUDISTAT", F_BIG, mix(theme().bottom, WHITE, (uint8_t)(255 * t)));
  text_center(160, 132, "by DXXTHLY", F_SMALL, mix(theme().bottom, DIM, (uint8_t)(255 * t)));
}
void ui_splash() {
  anim_t0 = millis();
  while (millis() - anim_t0 < 1900) {
    lcd_frame(scene_splash);
    uint32_t e = millis() - anim_t0;
    lcd_brightness(min<uint32_t>(cfg.bright, e * cfg.bright / 500));
  }
  cur_bright = cfg.bright;
}
bool want_setup() { bool f = force_setup; force_setup = false; return f || !cfg_ready() || digitalRead(PIN_BUTTON) == LOW; }

// ---------------------------------------------------------------- setup screen
static QR qr;
static void draw_qr(int x0, int y0, int s, int pad) {
  int q = qr.size * s;
  rrect(x0 - pad, y0 - pad, q + pad * 2, q + pad * 2, 10, WHITE);
  for (int y = 0; y < qr.size; y++)
    for (int x = 0; x < qr.size; x++)
      if (qr.dark(x, y)) fill(x0 + x * s, y0 + y * s, s, s, RGB(0, 0, 0));
}
static void scene_setup() {
  if (big_qr) {                                   // the 2.8" screen uses all of its height for it
    int H = has_touch() ? LCD_H : SCR_H, oy = (H - SCR_H) / 2;
    fill(0, 0, SCR_W, H, WHITE);
    int s = min((H - 16) / qr.size, 180 / qr.size), q = qr.size * s;   // leave room for the words at the sides
    draw_qr((SCR_W - q) / 2, (H - q) / 2, s, 0);
    int lx = (SCR_W - q) / 4, rx = SCR_W - lx;
    text_center(lx, oy + 70, "Scan", F_BODY, RGB(40, 48, 58));
    text_center(lx, oy + 90, "with your", F_SMALL, RGB(90, 98, 110));
    text_center(lx, oy + 104, "camera", F_SMALL, RGB(90, 98, 110));
    text_center(rx, oy + 76, has_touch() ? "Tap" : "Tap BOOT", F_SMALL, RGB(90, 98, 110));
    text_center(rx, oy + 90, "to go back", F_SMALL, RGB(90, 98, 110));
    return;
  }
  draw_background();
  text(14, 10, "Set up AUDISTAT", F_TITLE, WHITE);
  text(14, 42, "1  Scan the code, or join:", F_SMALL, DIM);
  text(28, 58, SETUP_AP_NAME, F_SMALL, accent());
  text(14, 80, "2  Setup page pops up", F_SMALL, DIM);
  text(28, 96, "(or open 192.168.4.1)", F_SMALL, FAINT);
  text(14, 118, has_touch() ? "3  Pick what it shows" : "3  Pick Steam or Spotify", F_SMALL, DIM);
  text(28, 134, "and press Save", F_SMALL, FAINT);
  if (!has_touch()) text(14, 154, "Tap BOOT for a bigger code", F_SMALL, FAINT);
  int s = 4, q = qr.size * s;
  draw_qr(SCR_W - q - 16, (SCR_H - q) / 2, s, 10);
}
void ui_setup_screen() {
  in_setup = true;
  qr_make(qr, "WIFI:T:nopass;S:" SETUP_AP_NAME ";;");
  lcd_brightness(cfg.bright);
  uint32_t last = 0;
  bool dirty = true;
  btn_was_down = btn_long_fired = digitalRead(PIN_BUTTON) == LOW;   // ignore a button still held from start-up
  for (;;) {
    portal_loop();
    upd_serial_loop();
    if (restart_at && millis() > restart_at) ESP.restart();
    if (button() == B_SHORT) { big_qr = !big_qr; dirty = true; }
    int tx, ty;
    static bool was_touched;
    bool touched = touch_read(tx, ty);
    if (touched && !was_touched) { big_qr = !big_qr; dirty = true; }
    was_touched = touched;
    if (dirty || millis() - last > 1000) {
      last = millis(); dirty = false;
      if (big_qr && has_touch()) lcd_frame_full(scene_setup); else lcd_frame(scene_setup);
    }
    delay(2);
  }
}

// ---------------------------------------------------------------- connecting
static void scene_connect() {
  draw_background();
  spinner(160, 56, 20);
  text_center(160, 92, "Connecting to Wi-Fi", F_BODY, WHITE);
  text_center(160, 114, cfg.ssid.c_str(), F_SMALL, accent());
  text_center(160, 146, "Hold BOOT for 5 seconds to change settings", F_SMALL, FAINT);
}
bool ui_connect() {
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    lcd_frame(scene_connect);
    button();
    if (restart_at && millis() > restart_at) ESP.restart();
  }
  return WiFi.status() == WL_CONNECTED;
}

// ---------------------------------------------------------------- pop-ups
static Alert toast;
static bool toast_on;
static uint32_t toast_t0;
static char info_title[24], info_a[48], info_b[48];
#define A_INFO 100

void ui_info(const char* title, const char* a, const char* b) {
  memset(&toast, 0, sizeof(toast));
  toast.kind = A_INFO; toast.idx = -1;
  strlcpy(info_title, title, sizeof(info_title));
  strlcpy(info_a, a, sizeof(info_a));
  strlcpy(info_b, b, sizeof(info_b));
  toast_on = true; toast_t0 = millis();
}
float ease(float t) { t = constrain(t, 0.0f, 1.0f); return 1 - (1 - t) * (1 - t) * (1 - t); }
bool toast_showing() { return toast_on; }
void toast_dismiss() { toast_on = false; }
void toast_show(const Alert& a) { toast = a; toast_on = true; toast_t0 = millis(); }
void draw_toast() {
  if (!toast_on) return;
  uint32_t e = millis() - toast_t0;
  float in = ease(e / 350.0f), out = e > 5600 ? ease((e - 5600) / 300.0f) : 0;
  int y = -72 + (int)(84 * in) - (int)(84 * out);
  const char* title; uint16_t col;
  switch (toast.kind) {
    case A_PLAYING:  title = running_mode == MODE_SERVER ? "NEW KILLS" : "NOW PLAYING"; col = C_GAME; break;
    case A_SWITCHED: title = "SWITCHED GAME";   col = C_GAME; break;
    case A_ONLINE:   title = "NOW ONLINE";      col = C_ON;   break;
    case A_STOPPED:  title = "STOPPED PLAYING"; col = C_AWAY; break;
    case A_OFFLINE:  title = "WENT OFFLINE";    col = C_OFF;  break;
    default:         title = info_title;        col = accent();
  }
  rrect(10, y - 1, 300, 66, 14, col, 70);                              // glow edge
  rrect(11, y, 298, 64, 13, RGB(14, 20, 28), 245);
  int tx = 22;
  if (running_mode == MODE_SERVER && toast.idx >= 0) { server_head(22, y + 12, 40, toast.idx); tx = 74; }
  else if (toast.idx >= 0 && toast.idx < nfriends) { avatar(22, y + 12, 40, friends[toast.idx], 9); tx = 74; }
  text(tx, y + 7, title, F_SMALL, col);
  uint32_t t = millis() - toast_t0;
  if (toast.kind == A_INFO) {
    text_marquee(tx, y + 22, 300 - tx, info_a, F_BODY, WHITE, t);
    text_marquee(tx, y + 42, 300 - tx, info_b, F_SMALL, DIM, t);
  } else {
    text_marquee(tx, y + 22, 300 - tx, toast.name, F_BODY, WHITE, t);
    char sub[80];
    snprintf(sub, sizeof(sub), toast.extra[0] ? "%s  \xC2\xB7  %s" : "%s", toast.sub, toast.extra);
    text_marquee(tx, y + 42, 300 - tx, sub, F_SMALL, toast.kind == A_STOPPED ? DIM : col, t);
  }
}

// ---------------------------------------------------------------- settings page QR code
static QR page_qr;
static String page_qr_ip;
void show_page_qr(int x, int y, int s) {
  String ip = WiFi.localIP().toString();
  if (ip != page_qr_ip) {                       // the address of the settings page, for a phone camera
    page_qr_ip = ip;
    char url[40]; snprintf(url, sizeof(url), "http://%s/", WiFi.localIP().toString().c_str());
    qr_make(page_qr, url);
  }
  int q = page_qr.size * s;
  rrect(x - 8, y - 8, q + 16, q + 16, 8, WHITE);
  for (int j = 0; j < page_qr.size; j++)
    for (int i = 0; i < page_qr.size; i++)
      if (page_qr.dark(i, j)) fill(x + i * s, y + j * s, s, s, RGB(0, 0, 0));
}

// ---------------------------------------------------------------- the main loop
static void steam_frame() { steam_scene(); draw_toast(); }
static void server_frame() { server_scene(); draw_toast(); }
static void music_frame() { music_scene(); draw_toast(); }

void ui_loop() {
  bars_live = true;
  if (settings_changed) { settings_changed = false; lcd_flip(cfg.flip); }
  if (background_changed) { background_changed = false; bg_load(); }
  update_brightness();

  int b = button();
  if (b == B_SHORT && toast_on) { toast_on = false; b = B_NONE; }   // a tap closes a pop-up first
  if (toast_on && millis() - toast_t0 > 5950) toast_on = false;

  if (has_touch()) {
    if (b == B_SHORT && deck_showing()) { deck_hide(); b = B_NONE; }   // BOOT puts the buttons away
    bool was = deck_showing();
    int press;
    if (deck_step(press)) {                         // the buttons are up: they own the screen
      if (!was) { music_ui_hide(); cur_bright = bright_target(); lcd_brightness(cur_bright); }   // wake straight up (night dimming included)
      if (running_mode == MODE_STEAM) steam_ui_step(B_NONE);   // keeps pop-ups and pages going
      if (restart_at && millis() > restart_at) ESP.restart();
      return;
    }
    if (press == 2) b = B_LONG;                    // holding the screen works like holding BOOT
    else if (press == 1 && b == B_NONE) b = B_SHORT;   // buttons off: tapping works like tapping BOOT
  }

  if (running_mode == MODE_SERVER) {
    server_ui_step(b);
    lcd_area(true);                                // 2.8" screen: the whole screen
    server_lock();
    lcd_frame(server_frame);
    server_unlock();
  } else if (running_mode != MODE_STEAM) {
    if (!music_ui_step(b)) {
      sp_lock();                                   // the album picture can't change mid-frame
      lcd_frame(music_frame);
      sp_unlock();
    }
  } else {
    steam_ui_step(b);
    steam_lock();
    lcd_area(!buttons_on());                       // 2.8" screen: Steam gets the whole screen (6 friends a page)
    lcd_frame(steam_frame);
    steam_unlock();
  }
  if (restart_at && millis() > restart_at) ESP.restart();
}
