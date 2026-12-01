// ui_music.cpp - the Spotify screens: now playing, the clock for when nothing
// plays, the screensavers, and the login / problem screens.
#include "ui_kit.h"
#include "spotify.h"
#include "net.h"
#include "gif.h"
#include "portal.h"
#include <WiFi.h>
#include <time.h>

enum Screen { SC_STATUS, SC_PLAYING, SC_CLOCK, SC_SAVER };
static Screen screen = SC_STATUS;
static NowPlaying cur;                     // copy of what's playing, taken once per frame
static uint32_t idle_since;                // when music stopped (0 while playing)
static uint32_t peek_until;                // BOOT tap: show the last song for a moment
static bool     saver_now;                 // BOOT hold: start the screensaver straight away
static uint32_t track_t0;                  // when the current song appeared (for scrolling text)
static char     last_id[40];
static uint32_t frame_ms, last_frame;      // time since the previous frame, for animations
static uint32_t gif_next;                  // when the next GIF frame is due
static bool     gif_running;

enum Saver { SV_STARS, SV_BOUNCE, SV_MATRIX, SV_ALBUM, SV_GIF, SV_OFF };
static uint8_t saver() { uint8_t t = cfg.ss_type; return t == SV_GIF && !gif_available() ? (uint8_t)SV_OFF : t; }   // no GIF set: nothing

// ---------------------------------------------------------------- clock helpers
static int huge_top() {                   // where the digits really start inside the big font's line
  Glyph g; memcpy_P(&g, &F_HUGE.g[0], sizeof(Glyph));
  return g.y;
}
static bool local_time(struct tm& tm) {
  time_t t = time(nullptr);
  if (t < 1700000000) return false;
  localtime_r(&t, &tm);
  return true;
}
// "9:41" plus "PM" (or "21:41" and nothing)
static void clock_parts(char* digits, char* ampm) {
  struct tm tm;
  ampm[0] = 0;
  if (!local_time(tm)) { strcpy(digits, "0:00"); return; }
  if (cfg.h24) sprintf(digits, "%02d:%02d", tm.tm_hour, tm.tm_min);
  else { sprintf(digits, "%d:%02d", tm.tm_hour % 12 ? tm.tm_hour % 12 : 12, tm.tm_min); strcpy(ampm, tm.tm_hour < 12 ? "AM" : "PM"); }
}
static void date_text(char* out, size_t n) {
  static const char* const DAYS[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
  static const char* const MONTHS[] = { "January", "February", "March", "April", "May", "June", "July",
                                        "August", "September", "October", "November", "December" };
  struct tm tm;
  if (!local_time(tm)) { strlcpy(out, "Waiting for the time...", n); return; }
  snprintf(out, n, "%s, %s %d", DAYS[tm.tm_wday], MONTHS[tm.tm_mon], tm.tm_mday);
}
static void mmss(char* out, uint32_t ms) {
  uint32_t s = ms / 1000;
  if (s >= 3600) sprintf(out, "%u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
  else sprintf(out, "%u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
}
// big clock centred on cx, digits' top at y
static void big_clock(int cx, int y, uint16_t col) {
  char d[8], ap[4];
  clock_parts(d, ap);
  int w = text_width(d, F_HUGE), wa = ap[0] ? text_width(ap, F_TITLE) + 6 : 0;
  int x = cx - (w + wa) / 2;
  text(x, y - huge_top(), d, F_HUGE, col);
  if (ap[0]) text(x + w + 6, y + 2, ap, F_TITLE, mix(col, 0, 90));
}

// ---------------------------------------------------------------- album art
static void album(int x, int y, int size, int radius) {
  const uint16_t* a = sp_art();
  if (a) {
    rrect(x + 2, y + 4, size, size, radius, 0, 80);          // soft shadow
    if (size == ART) image(x, y, ART, ART, a, radius);
    else image_scaled(x, y, size, size, a, ART, ART, radius);
    return;
  }
  // no picture yet: a little record
  int cx = x + size / 2, cy = y + size / 2, r = size / 2;
  dot(cx, cy, r, RGB(16, 16, 20));
  for (int k = r - 6; k > r / 2; k -= 5) ring(cx, cy, k, 1, RGB(34, 34, 40), 0, 1);
  dot(cx, cy, r / 3, accent());
  dot(cx, cy, 3, RGB(16, 16, 20));
}

// ---------------------------------------------------------------- now playing
static void eq_bars(int x, int y) {
  float t = millis() / 1000.0f;
  for (int i = 0; i < 3; i++) {
    int h = 3 + (int)(7 * (0.5f + 0.5f * sinf(t * (5.1f + i * 1.7f) + i * 2.1f)));
    fill(x + i * 4, y + 10 - h, 3, h, accent());
  }
}

static void scene_playing() {
  draw_background();
  album(14, 16, ART, 10);
  const int X = 140, W = 168;
  uint32_t t = millis() - track_t0;
  uint32_t pos0 = cur.progress_ms + (cur.playing ? millis() - cur.rx_at : 0);
  bool ended = cur.playing && cur.duration_ms && pos0 >= cur.duration_ms + 1500;   // waiting to hear what's next
  const char* label = ended ? "NEXT SONG..." : !cur.playing ? "PAUSED" : cur.episode ? "PODCAST" : "NOW PLAYING";
  int lx = text(X, 14, label, F_SMALL, accent());
  if (cur.playing && !ended) eq_bars(lx + 6, 15);
  char c[12]; clock_text(c);
  text_right(SCR_W - 12, 14, c, F_SMALL, DIM);
  text_marquee(X, 31, W, cur.title[0] ? cur.title : "Nothing playing", F_TITLE, WHITE, t);
  text_marquee(X, 58, W, cur.artist, F_BODY, accent(), t);
  text_marquee(X, 80, W, cur.album, F_SMALL, DIM, t);
  if (cur.device[0]) {
    char dev[56]; snprintf(dev, sizeof(dev), "on %s", cur.device);
    text_marquee(X, 104, W, dev, F_SMALL, FAINT, t);
  }
  // progress
  uint32_t dur = cur.duration_ms, pos = cur.progress_ms + (cur.playing ? millis() - cur.rx_at : 0);
  if (dur && pos > dur) pos = dur;
  int bw = 292, fw = dur ? (int)((uint64_t)bw * min(pos, dur) / dur) : 0;
  rrect(14, 141, bw, 4, 2, WHITE, 40);
  if (fw > 2) rrect(14, 141, fw, 4, 2, accent());
  dot(14 + fw, 143, cur.playing ? 5 : 4, WHITE);
  char a[12], b[13];
  mmss(a, pos);
  b[0] = '-'; mmss(b + 1, dur > pos ? dur - pos : 0);
  text(14, 151, a, F_SMALL, DIM);
  text_right(SCR_W - 14, 151, b, F_SMALL, DIM);
}

// ---------------------------------------------------------------- clock (nothing playing)
static void scene_clock() {
  draw_background();
  big_clock(160, 20, WHITE);
  char d[40]; date_text(d, sizeof(d));
  text_center(160, 94, d, F_BODY, DIM);
  if (cur.active && cur.title[0]) {                          // the last song, with a small picture
    char line[220]; snprintf(line, sizeof(line), "%s  \xC2\xB7  %s", cur.title, cur.artist);
    int w = min(text_width(line, F_SMALL), 240), x = 160 - (w + 30) / 2;
    album(x, 119, 22, 5);
    text_marquee(x + 30, 123, 240, line, F_SMALL, FAINT, millis() - track_t0);
  }
  if (running_mode == MODE_NONE) return;                     // buttons only: no music stats
  char s[64];
  if (today_tracks) snprintf(s, sizeof(s), "Today: %u song%s  \xC2\xB7  %u min listened", today_tracks, today_tracks == 1 ? "" : "s", (unsigned)(today_ms / 60000));
  else strcpy(s, "Nothing playing");
  text_center(160, 150, s, F_SMALL, FAINT);
}

// ---------------------------------------------------------------- screensavers
// (moved once per frame in step_saver(); the scenes only draw)
#define NSTARS 70
static struct { float x, y, z; } stars[NSTARS];
static float bx = 40, by = 30, bvx = 38, bvy = 27;          // bouncing clock, pixels per second
static uint8_t bcol;
static const uint16_t BOUNCE[] = { RGB(102, 192, 244), RGB(255, 94, 180), RGB(164, 208, 7), RGB(255, 170, 60),
                                   RGB(160, 140, 255), RGB(80, 224, 200), RGB(240, 240, 245) };
#define MCOLS 32
#define MROWS 14
static float mhead[MCOLS], mspeed[MCOLS];
static uint8_t mlen[MCOLS];
static char mch[MCOLS][MROWS];
static bool saver_ready;

static void star_reset(int i, bool anywhere) {
  stars[i].x = ((int)(esp_random() % 2000) - 1000) / 1000.0f;
  stars[i].y = ((int)(esp_random() % 2000) - 1000) / 1000.0f;
  stars[i].z = anywhere ? 0.1f + (esp_random() % 900) / 1000.0f : 1.0f;
}
static char matrix_char() {
  static const char* C = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$+-*<>=#%";
  return C[esp_random() % 45];
}
static void saver_init() {
  for (int i = 0; i < NSTARS; i++) star_reset(i, true);
  for (int c = 0; c < MCOLS; c++) {
    mhead[c] = -(float)(esp_random() % 20); mspeed[c] = 6 + esp_random() % 10; mlen[c] = 5 + esp_random() % 8;
    for (int r = 0; r < MROWS; r++) mch[c][r] = matrix_char();
  }
  saver_ready = true;
}
static void step_saver(float dt) {
  if (!saver_ready) saver_init();
  for (int i = 0; i < NSTARS; i++) {                          // fly through the stars
    stars[i].z -= dt * 0.22f;
    if (stars[i].z < 0.05f) star_reset(i, false);
  }
  const int BW = 150, BH = 78;                               // bounce off the edges, new colour each time
  bx += bvx * dt; by += bvy * dt;
  if (bx < 0) { bx = 0; bvx = -bvx; bcol++; }
  if (by < 0) { by = 0; bvy = -bvy; bcol++; }
  if (bx > SCR_W - BW) { bx = SCR_W - BW; bvx = -bvx; bcol++; }
  if (by > SCR_H - BH) { by = SCR_H - BH; bvy = -bvy; bcol++; }
  for (int c = 0; c < MCOLS; c++) {                           // rain
    mhead[c] += mspeed[c] * dt;
    if (mhead[c] - mlen[c] > MROWS) { mhead[c] = -(float)(esp_random() % 8); mspeed[c] = 6 + esp_random() % 10; mlen[c] = 5 + esp_random() % 8; }
    if (esp_random() % 6 == 0) mch[c][esp_random() % MROWS] = matrix_char();
  }
}

static void saver_stars() {
  fill(0, 0, SCR_W, SCR_H, 0);
  for (int i = 0; i < NSTARS; i++) {
    int sx = 160 + (int)(stars[i].x / stars[i].z * 160), sy = 85 + (int)(stars[i].y / stars[i].z * 100);
    if (sx < 0 || sx >= SCR_W || sy < 0 || sy >= SCR_H) continue;
    uint8_t b = (uint8_t)min(255.0f, (1.0f - stars[i].z) * 300);
    dot(sx, sy, stars[i].z < 0.3f ? 2 : 1, mix(0, WHITE, b));
  }
  rrect(74, 50, 172, 68, 16, 0, 110);
  char d[8], ap[4]; clock_parts(d, ap);
  char c[12]; snprintf(c, sizeof(c), "%s%s%s", d, ap[0] ? " " : "", ap);
  text_center(160, 58, c, F_BIG, WHITE);
  char dt[40]; date_text(dt, sizeof(dt));
  text_center(160, 96, dt, F_SMALL, DIM);
}
static void saver_bounce() {
  fill(0, 0, SCR_W, SCR_H, 0);
  uint16_t col = BOUNCE[bcol % 7];
  int x = (int)bx, y = (int)by;
  rrect(x, y, 150, 78, 12, col, 30);
  char d[8], ap[4]; clock_parts(d, ap);
  char c[12]; snprintf(c, sizeof(c), "%s%s%s", d, ap[0] ? " " : "", ap);
  text_center(x + 75, y + 10, c, F_BIG, col);
  char dt[40]; date_text(dt, sizeof(dt));
  text_center(x + 75, y + 52, dt, F_SMALL, mix(col, 0, 110));
}
static void saver_matrix() {
  fill(0, 0, SCR_W, SCR_H, 0);
  for (int c = 0; c < MCOLS; c++) {
    int head = (int)mhead[c];
    for (int r = 0; r < MROWS; r++) {
      int y = r * 12 + 1;
      if (y + 12 <= strip_top() || y >= strip_bottom()) continue;    // only rows in this strip
      int age = head - r;
      if (age < 0 || age > mlen[c]) continue;
      uint16_t col = age == 0 ? RGB(210, 255, 220) : mix(RGB(0, 230, 80), 0, (uint8_t)(age * 230 / (mlen[c] + 1)));
      char s[2] = { mch[c][r], 0 };
      text_center(c * 10 + 5, y - 2, s, F_SMALL, col);
    }
  }
}
static void saver_album() {
  if (sp_have_accent) draw_background_tinted(sp_accent, 40);
  else vgradient(0, 0, SCR_W, SCR_H, RGB(14, 14, 20), 0);
  float t = millis() / 1000.0f;
  int size = 96, x = 112 + (int)(70 * sinf(t * 0.21f)), y = 30 + (int)(22 * sinf(t * 0.33f + 1));
  album(x, y, size, 12);
  char c[12]; clock_text(c);
  text_right(SCR_W - 12, 10, c, F_BODY, mix(WHITE, 0, 60));
  if (cur.title[0]) {
    if (text_width(cur.title, F_SMALL) <= size + 80) text_center(x + size / 2, y + size + 8, cur.title, F_SMALL, DIM);
    else text_marquee(x - 40, y + size + 8, size + 80, cur.title, F_SMALL, DIM, millis() - track_t0);
  }
}

static void scene_saver() {
  switch (saver()) {
    case SV_OFF:    fill(0, 0, SCR_W, SCR_H, 0); break;           // nothing (the backlight goes off too)
    case SV_BOUNCE: saver_bounce(); break;
    case SV_MATRIX: saver_matrix(); break;
    case SV_ALBUM:  saver_album();  break;
    default:        saver_stars();  break;
  }
}

// ---------------------------------------------------------------- login / problems
static void scene_status() {
  draw_background();
  uint8_t s = sp_status;
  if (s == SP_NEED_LOGIN) {
    text(14, 12, "Log in to Spotify", F_TITLE, WHITE);
    text(14, 46, "1  Scan the code, or open", F_SMALL, DIM);
    text(28, 62, HOST_NAME ".local", F_SMALL, accent());
    text(14, 86, "2  Press \"Log in with Spotify\"", F_SMALL, DIM);
    text(14, 110, "3  Paste the address you land on", F_SMALL, DIM);
    char ip[24]; snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
    text(14, 148, ip, F_SMALL, FAINT);
    show_page_qr(222, 46, 3);
    return;
  }
  const char *a = "", *b = "";
  bool bad = false;
  switch (s) {
    case SP_LOGGING_IN: a = "Logging in to Spotify";  b = "Almost there..."; break;
    case SP_LOADING:    a = "Connecting to Spotify";  b = "Play something on any device"; break;
    case SP_NO_WIFI:    a = "Wi-Fi disconnected";     b = "Reconnecting..."; break;
    case SP_NET_ERROR:  a = "Can't reach Spotify";    b = "Trying again shortly"; break;
    case SP_DENIED:     a = "Spotify said no"; b = "It needs Spotify Premium, and the app must be yours"; bad = true; break;
  }
  if (bad) error_badge(160, 52); else spinner(160, 52, 18);
  text_center(160, 82, a, F_BODY, WHITE);
  if (text_width(b, F_SMALL) <= 300) text_center(160, 106, b, F_SMALL, DIM);
  else text_marquee(10, 106, 300, b, F_SMALL, DIM, millis());
  if (s == SP_NET_ERROR && net_diag[0]) {
    char why[40]; snprintf(why, sizeof(why), net_last_code < 0 ? "Couldn't connect (error %d)" : "Spotify answered %d", net_last_code);
    text_center(160, 128, why, F_SMALL, FAINT);
    if (text_width(net_diag, F_SMALL) <= 304) text_center(160, 146, net_diag, F_SMALL, FAINT);
    else text_marquee(8, 146, 304, net_diag, F_SMALL, FAINT, millis());
  } else if (s == SP_LOADING || s == SP_LOGGING_IN) {
    text_center(160, 136, net_stage, F_SMALL, FAINT);
  } else if (s == SP_DENIED) {
    char ip[40]; snprintf(ip, sizeof(ip), "Help: %s.local", HOST_NAME);
    text_center(160, 136, ip, F_SMALL, accent());
  }
}

// ---------------------------------------------------------------- per frame
void music_scene() {
  switch (screen) {
    case SC_PLAYING: scene_playing(); break;
    case SC_CLOCK:   scene_clock();   break;
    case SC_SAVER:   scene_saver();   break;
    default:         scene_status();  break;
  }
}

void music_ui_begin() {}
bool music_screen_off() { return screen == SC_SAVER && saver() == SV_OFF; }
bool music_saver_showing() { return screen == SC_SAVER; }
void music_ui_hide() { if (gif_running) { gif_stop(); gif_running = false; } }

bool music_ui_step(int b) {
  uint32_t now = millis();
  if (gif_changed) { gif_changed = false; gif_running = false; }   // a new GIF was uploaded (the old one is closed)
  frame_ms = last_frame ? now - last_frame : 0;
  last_frame = now;

  uint8_t s = SP_OK;
  if (running_mode == MODE_NONE) memset(&cur, 0, sizeof(cur));      // buttons only: always "nothing playing"
  else { sp_lock(); cur = np; s = sp_status; sp_unlock(); }
  if (strcmp(cur.id, last_id)) { strcpy(last_id, cur.id); track_t0 = now; peek_until = 0; saver_now = false; }
  if (cur.playing) idle_since = 0; else if (!idle_since) idle_since = now;

  // which screen
  Screen next;
  bool problem = s == SP_NEED_LOGIN || s == SP_LOGGING_IN || s == SP_DENIED;
  if (problem || (!cur.active && s != SP_OK)) next = SC_STATUS;
  else if (saver_now) next = SC_SAVER;
  else if (cur.playing || now < peek_until || (cur.active && now - idle_since < 20000)) next = SC_PLAYING;
  else if (cfg.ss_after && now - idle_since > cfg.ss_after * 60000UL) next = SC_SAVER;
  else next = SC_CLOCK;

  // the button: tap shows the last song for a while (or ends a preview), hold previews the screensaver
  if (b == B_SHORT) {
    if (saver_now) saver_now = false;
    else if (next == SC_SAVER && !cur.active) { idle_since = now; next = SC_CLOCK; }   // wake up to the clock
    else if (next != SC_PLAYING && cur.active) { peek_until = now + 15000; next = SC_PLAYING; }
    else if (next == SC_PLAYING) { peek_until = 0; if (!cur.playing) idle_since = now - 20000; }
  } else if (b == B_LONG && next != SC_STATUS) {
    saver_now = !saver_now;
    if (saver_now) next = SC_SAVER;
  }

  if (next != screen && gif_running) { gif_stop(); gif_running = false; }
  screen = next;

  if (screen == SC_SAVER) {
    if (saver() == SV_GIF) {                                 // GIFs draw themselves, straight to the screen
      if (!gif_running) { gif_running = gif_start(); gif_next = now; }
      if (gif_running) {
        if ((int32_t)(now - gif_next) >= 0) gif_next = now + gif_frame();
        return true;
      }
    }
    step_saver(min<uint32_t>(frame_ms, 100) / 1000.0f);
  }
  return false;
}
