// ui_steam.cpp - the Steam screens: friends list, spotlight, "recently online"
// and the loading / problem screens.
#include "ui_kit.h"
#include "steam.h"
#include "net.h"
#include "portal.h"
#include <WiFi.h>

static uint16_t group_colour(uint8_t g) { return g == G_PLAYING ? C_GAME : g == G_ONLINE ? C_ON : g == G_AWAY ? C_AWAY : C_OFF; }

// a friend's picture, or a coloured tile with their initial while it loads
void avatar(int x, int y, int size, const Friend& f, int radius) {
  const uint16_t* px = avatar_of(f);
  if (px) { image_scaled(x, y, size, size, px, AV_SIZE, AV_SIZE, radius); return; }
  uint32_t h = 0;
  for (const char* s = f.name; *s; s++) h = h * 31 + (uint8_t)*s;
  static const uint16_t tiles[] = { RGB(70, 90, 140), RGB(120, 70, 130), RGB(60, 120, 110), RGB(140, 90, 60), RGB(90, 110, 60) };
  rrect(x, y, size, size, radius, tiles[h % 5]);
  char init[2] = { f.name[0] ? (char)toupper(f.name[0]) : '?', 0 };
  const Font& fo = size > 40 ? F_BIG : F_BODY;
  text_center(x + size / 2, y + (size - fo.height) / 2, init, fo, WHITE);
}
static void status_dot(int cx, int cy, uint8_t group) {
  dot(cx, cy, 6, RGB(12, 16, 22));
  dot(cx, cy, 4, group_colour(group));
}

enum View { V_LIST, V_SPOTLIGHT };
static View view = V_LIST;
static int page, prev_page, spot;
static uint32_t page_t0, slide_t0;
static bool sliding;
#define PER_PAGE ((SCR_H - 37) / 33)    // 4 rows, or 6 when it fills the 2.8" screen
#define OY ((SCR_H - 170) / 2)           // centres the other views on the taller screen

static int list_pages() { return max(1, (norder + PER_PAGE - 1) / PER_PAGE); }
static int total_pages() { return list_pages() + (cfg.show_recent && nrecent ? 1 : 0); }
static bool is_recent_page(int p) { return p >= list_pages(); }

static void header(const char* label) {
  shade(0, 0, SCR_W, 26, 0, 120);
  shade(0, 26, SCR_W, 1, accent(), 60);
  int x = text(10, 4, label, F_BODY, WHITE) + 12;
  if (have_data && !is_recent_page(page)) {
    const uint8_t g[3] = { G_PLAYING, G_ONLINE, G_AWAY };
    for (int i = 0; i < 3; i++) {
      if (!counts[g[i]]) continue;
      char n[6]; sprintf(n, "%u", counts[g[i]]);
      dot(x + 3, 13, 3, group_colour(g[i]));
      x = text(x + 10, 5, n, F_SMALL, DIM) + 10;
    }
  }
  char c[12]; clock_text(c);
  int cx = SCR_W - 10 - text_width(c, F_BODY);
  text(cx, 4, c, F_BODY, WHITE);
  if (steam_status == S_NO_WIFI || steam_status == S_NET_ERROR) dot(cx - 10, 13, 3, C_BAD);
}

static void friend_row(int ox, int y, const Friend& f, bool recent_row, bool last) {
  avatar(ox + 10, y, 32, f, 7);
  if (!recent_row) status_dot(ox + 39, y + 29, f.group);
  uint32_t t = millis() - page_t0;
  text_marquee(ox + 52, y - 1, 190, f.name, F_BODY, recent_row ? DIM : WHITE, t);
  char right[20] = "";
  uint32_t now = now_unix();
  if (recent_row) {
    format_ago(right, f.lastoff);
    text(ox + 52, y + 17, "Last online", F_SMALL, FAINT);
  } else {
    const char* line = f.group == G_PLAYING ? f.game : state_name(f.state);
    text_marquee(ox + 52, y + 17, 190, line, F_SMALL, group_colour(f.group), t);
    if (f.since && now > f.since) format_duration(right, now - f.since);
  }
  if (right[0]) text_right(ox + SCR_W - 10, y + 1, right, F_SMALL, FAINT);
  if (!last) shade(ox + 52, y + 33, SCR_W - 62, 1, WHITE, 14);
}

static void list_page(int p, int ox) {
  if (is_recent_page(p)) {
    for (int i = 0; i < PER_PAGE && i < nrecent; i++) friend_row(ox, 31 + i * 33, friends[recent[i]], true, i == PER_PAGE - 1);
    return;
  }
  if (!norder) {
    dot(ox + 160, OY + 70, 22, accent(), 40);
    dot(ox + 160, OY + 70, 12, accent(), 90);
    text_center(ox + 160, OY + 102, "Nobody's online right now", F_BODY, WHITE);
    char ago[24]; format_ago(ago, last_update);
    char line[40]; snprintf(line, sizeof(line), "Checked %s", ago);
    text_center(ox + 160, OY + 124, line, F_SMALL, FAINT);
    return;
  }
  for (int i = 0; i < PER_PAGE; i++) {
    int k = p * PER_PAGE + i;
    if (k >= norder) break;
    friend_row(ox, 31 + i * 33, friends[order[k]], false, i == PER_PAGE - 1);
  }
}

static void page_dots() {
  int n = total_pages();
  if (n < 2) return;
  int w = (n - 1) * 10, x0 = 160 - w / 2;
  for (int i = 0; i < n; i++) dot(x0 + i * 10, SCR_H - 5, i == page ? 3 : 2, i == page ? accent() : FAINT);
}

static void scene_list() {
  draw_background();
  if (sliding) {
    float t = ease((millis() - slide_t0) / 420.0f);
    int off = (int)(SCR_W * t);
    list_page(prev_page, -off);
    list_page(page, SCR_W - off);
  } else list_page(page, 0);
  // the next page's pictures load while this one is showing, so they're there when it slides in
  int np = (page + 1) % total_pages();
  if (!is_recent_page(np)) for (int i = 0; i < PER_PAGE; i++) { int k = np * PER_PAGE + i; if (k < norder) avatar_soon(friends[order[k]]); }
  else for (int i = 0; i < PER_PAGE && i < nrecent; i++) avatar_soon(friends[recent[i]]);
  header(is_recent_page(page) ? "Recently online" : "Friends");
  page_dots();
}

static void scene_spotlight() {
  draw_background();
  header("Spotlight");
  if (!norder) { text_center(160, OY + 80, "Nobody's online right now", F_BODY, WHITE); return; }
  int idx = order[spot % norder];
  const Friend& f = friends[idx];
  uint16_t col = group_colour(f.group);
  ring(56, OY + 92, 38, 3, col, 0, 1);                    // status-coloured ring around a round picture
  const uint16_t* big = big_avatar(idx);
  if (big) image(24, OY + 60, 64, 64, big, 32);
  else avatar(24, OY + 60, 64, f, 32);
  uint32_t t = millis() - page_t0;
  text_marquee(112, OY + 44, 198, f.name, F_TITLE, WHITE, t);
  text(112, OY + 72, f.group == G_PLAYING ? "Playing" : state_name(f.state), F_SMALL, col);
  if (f.group == G_PLAYING) text_marquee(112, OY + 88, 198, f.game, F_BODY, WHITE, t);
  uint32_t now = now_unix();
  if (f.since && now > f.since) {
    char d[20], line[32];
    format_duration(d, now - f.since);
    if (now - f.since < 60) strcpy(line, "just started");
    else snprintf(line, sizeof(line), "for %s", d);
    text(112, OY + (f.group == G_PLAYING ? 110 : 90), line, F_SMALL, DIM);
  }
  char pos[16]; sprintf(pos, "%d of %d", spot % norder + 1, norder);
  text_right(310, OY + 140, pos, F_SMALL, FAINT);
  float prog = min(1.0f, (millis() - page_t0) / (cfg.page_secs * 1000.0f));
  rrect(112, OY + 160, 198, 3, 1, RGB(40, 50, 62));
  rrect(112, OY + 160, max(3, (int)(198 * prog)), 3, 1, accent());
}

static void scene_status() {                    // loading / problems
  draw_background();
  header("Friends");
  const char *a = "", *b = "";
  bool spin = false;
  switch (steam_status) {
    case S_LOADING:   a = "Loading your friends"; b = "Friends who appear offline won't show"; spin = true; break;
    case S_NO_WIFI:   a = "Wi-Fi disconnected";   b = "Reconnecting...";                         spin = true; break;
    case S_NET_ERROR: a = "Can't reach Steam";    b = "Trying again shortly";                    spin = true; break;
    case S_BAD_KEY:   a = "Steam rejected the API key"; b = "Fix it on the settings page:"; break;
    case S_PRIVATE:   a = "Your friends list is private"; b = "On Steam: Edit Profile > Privacy Settings"; break;
    case S_BAD_ID:    a = "Couldn't find that Steam profile"; b = "Fix it on the settings page:"; break;
  }
  if (spin) spinner(160, OY + 66, 18);
  else error_badge(160, OY + 66);
  text_center(160, OY + 96, a, F_BODY, WHITE);
  if (text_width(b, F_SMALL) <= 300) text_center(160, OY + 118, b, F_SMALL, DIM);
  else text_marquee(10, OY + 118, 300, b, F_SMALL, DIM, millis());
  if (steam_status == S_LOADING && net_stage[0]) text_center(160, OY + 140, net_stage, F_SMALL, FAINT);
  if (steam_status == S_NET_ERROR) {
    char why[48]; int c = net_last_code;
    if (c == -100)     strcpy(why, "Steam's reply was cut short");
    else if (c == 429) strcpy(why, "Steam says: too many requests, waiting");
    else if (c >= 500) snprintf(why, sizeof(why), "Steam is having problems (%d)", c);
    else if (c > 0)    snprintf(why, sizeof(why), "Steam answered with code %d", c);
    else               snprintf(why, sizeof(why), "Couldn't connect (error %d)", c);
    text_center(160, OY + 136, why, F_SMALL, FAINT);
    if (net_diag[0]) {
      if (text_width(net_diag, F_SMALL) <= 304) text_center(160, OY + 152, net_diag, F_SMALL, FAINT);
      else text_marquee(8, OY + 152, 304, net_diag, F_SMALL, FAINT, millis());
    }
  }
  if (steam_status == S_PRIVATE) text_center(160, OY + 138, "Set \"Friends List\" to Public", F_SMALL, accent());
  if (steam_status == S_BAD_KEY || steam_status == S_BAD_ID) {
    char ip[48]; snprintf(ip, sizeof(ip), "%s.local  or  %s", HOST_NAME, WiFi.localIP().toString().c_str());
    text_center(160, OY + 138, ip, F_SMALL, accent());
  }
}

void steam_scene() {
  if (!have_data) scene_status();
  else if (view == V_SPOTLIGHT) scene_spotlight();
  else scene_list();
}

static void next_page() {
  int n = total_pages();
  prev_page = page;
  page = (page + 1) % n;
  if (page != prev_page) { sliding = true; slide_t0 = millis(); }
  page_t0 = millis();
}

void steam_ui_step(int b) {
  if (b == B_SHORT) {
    if (view == V_SPOTLIGHT) { spot++; page_t0 = millis(); }
    else next_page();
  } else if (b == B_LONG) {
    view = view == V_LIST ? V_SPOTLIGHT : V_LIST;
    page_t0 = millis();
  }
  // automatic page turns (not while a pop-up is up)
  uint32_t now = millis();
  if (now - page_t0 > cfg.page_secs * 1000UL && !toast_showing()) {
    if (view == V_SPOTLIGHT) { spot++; page_t0 = now; }
    else if (total_pages() > 1) next_page();
    else page_t0 = now;
  }
  if (sliding && now - slide_t0 > 420) sliding = false;
  // pop-ups: the next one when the current one is done
  Alert a;
  if (!toast_showing() && steam_next_alert(a)) toast_show(a);

  steam_lock();
  if (page >= total_pages()) page = 0;
  if (view == V_SPOTLIGHT && norder) steam_want_big(order[spot % norder]);
  steam_unlock();
}
