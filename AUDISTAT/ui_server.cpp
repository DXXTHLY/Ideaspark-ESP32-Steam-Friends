// ui_server.cpp - the game-server stats screens (Server Edition): a card for each
// player you follow, then a leaderboard of all of them. Sized for both screens.
#include "ui_kit.h"
#include "ui.h"
#include "gameserver.h"
#include "net.h"
#include <WiFi.h>

static int page, prev_page;                       // pages: one card per player, then the leaderboard page(s)
static uint32_t page_t0, slide_t0;
static bool sliding;
static const uint16_t C_GOLD = RGB(255, 204, 77), C_PINK = RGB(255, 122, 182), C_SKY = RGB(108, 197, 255);
#define ROWS ((SCR_H - 37) / 33)                  // leaderboard rows: 4, or 6 on the 2.8" screen
#define BIG  (SCR_H > 200)                        // the 2.8" screen

static int board_pages() { return max(1, (nsplayers + ROWS - 1) / ROWS); }
static int total_pages() { return nsplayers + board_pages(); }
static bool is_board(int p) { return p >= nsplayers; }

static uint8_t rank_stat() { return srv_has(cfg.srv_rank) ? cfg.srv_rank : ST_MONEY; }   // ST_COUNT is K/D
static double rank_value(const SrvPlayer& p) { return rank_stat() >= ST_COUNT ? kd(p) : p.v[rank_stat()]; }
static const char* rank_label() { return rank_stat() >= ST_COUNT ? "K/D" : stat_label(rank_stat()); }
static void rank_text(char* out, const SrvPlayer& p) {
  if (rank_stat() >= ST_COUNT) sprintf(out, "%.2f", kd(p)); else stat_text(out, rank_stat(), p.v[rank_stat()]);
}
// the stats this server has, in the order the card shows them (ST_COUNT is K/D)
static int card_stats(uint8_t* out, int max, bool with_playtime) {
  const uint8_t ORDER[] = { ST_MONEY, ST_SHARDS, ST_COUNT, ST_KILLS, ST_DEATHS, ST_PLAYTIME, ST_MOBS, ST_PLACED, ST_BROKEN, ST_SOLD, ST_SPENT };
  int n = 0;
  for (uint8_t st : ORDER)
    if (n < max && srv_has(st) && (with_playtime || st != ST_PLAYTIME)) out[n++] = st;
  return n;
}
static uint16_t stat_color(uint8_t st) { return st == ST_MONEY ? C_GOLD : st == ST_SHARDS ? C_PINK : st == ST_COUNT ? C_SKY : WHITE; }
static void stat_value(char* out, const SrvPlayer& p, uint8_t st) {
  if (!p.have) strcpy(out, "-");
  else if (st == ST_COUNT) sprintf(out, "%.2f", kd(p));
  else stat_text(out, st, p.v[st]);
}

static void header(const char* label, uint16_t col) {
  shade(0, 0, SCR_W, 26, 0, 120);
  shade(0, 26, SCR_W, 1, C_PINK, 60);
  text(10, 4, label, F_BODY, col);
  char c[12]; clock_text(c);
  int cx = SCR_W - 10 - text_width(c, F_BODY);
  text(cx, 4, c, F_BODY, WHITE);
  if (srv_status == V_NO_WIFI || srv_status == V_NET_ERROR) dot(cx - 10, 13, 3, C_BAD);
}
static void page_dots() {
  int n = total_pages();
  if (n < 2 || n > 24) return;
  int gap = n > 12 ? 7 : 10, x0 = SCR_W / 2 - (n - 1) * gap / 2;
  for (int i = 0; i < n; i++) dot(x0 + i * gap, SCR_H - 5, i == page ? 3 : 2, i == page ? C_PINK : FAINT);
}
static void stat_block(int x, int y, const char* label, const char* value, uint16_t col) {
  text(x, y, label, F_SMALL, FAINT);
  text(x, y + 12, value, F_BODY, col);
}
static void status_line(int x, int y, const SrvPlayer& p, int maxw) {
  char s[64];
  if (p.missing) { text_marquee(x, y, maxw, "Username not found", F_SMALL, C_BAD, millis()); return; }
  if (!srv_def().online) {                       // this server doesn't say who's online: say how fresh the stats are
    if (!p.have) strcpy(s, "Loading...");
    else if (p.upd && now_unix() > p.upd) { char a[16]; format_ago(a, p.upd); snprintf(s, sizeof(s), "Updated %s", a); }
    else strcpy(s, "Stats loaded");
    text_marquee(x, y, maxw, s, F_SMALL, DIM, millis());
    return;
  }
  if (p.online) snprintf(s, sizeof(s), p.where[0] ? "Online  \xC2\xB7  %s" : "Online now", p.where);
  else if (p.seen) { char a[16]; format_ago(a, p.seen); snprintf(s, sizeof(s), "Last seen %s", a); }
  else strcpy(s, p.have ? "Offline" : "Loading...");
  text_marquee(x, y, maxw, s, F_SMALL, p.online ? C_GAME : DIM, millis());
}
static void today_pill(int x, int y, int w, const SrvPlayer& p) {
  double m = stat_today(p, ST_MONEY), k = stat_today(p, ST_KILLS);
  char a[20], s[64];
  bool up = m > 0 || k > 0;
  if (!p.have) return;
  if (m != 0 || k != 0) {
    stat_text(a, ST_MONEY, m, true);
    if (k > 0) snprintf(s, sizeof(s), "%s and +%d kill%s today", a, (int)k, k == 1 ? "" : "s"); else snprintf(s, sizeof(s), "%s today", a);
  } else strcpy(s, "No change today yet");
  rrect(x, y, w, 18, 9, up ? C_GAME : WHITE, up ? 38 : 14);
  text(x + 10, y + 2, s, F_SMALL, up ? C_GAME : DIM);
}
static void money_graph(int x, int y, int w, int h, const SrvPlayer& p) {
  float pts[8]; int n = 0;
  for (int i = 0; i < 7; i++) if (p.hist[i] > 0) pts[n++] = p.hist[i];
  pts[n++] = p.v[ST_MONEY];
  if (n < 2) { text(x, y + h / 2 - 14, "7 day graph", F_SMALL, FAINT); text(x, y + h / 2 + 2, "fills daily", F_SMALL, FAINT); return; }
  float lo = pts[0], hi = pts[0];
  for (int i = 1; i < n; i++) { lo = min(lo, pts[i]); hi = max(hi, pts[i]); }
  if (hi - lo < 1) { hi = lo + 1; }
  for (int i = 1; i < n; i++) {                                 // thick-ish line from little dots
    float x0 = x + (i - 1) * w / (n - 1.0f), x1 = x + i * w / (n - 1.0f);
    float y0 = y + h - (pts[i - 1] - lo) * h / (hi - lo), y1 = y + h - (pts[i] - lo) * h / (hi - lo);
    for (int k = 0; k <= 12; k++) dot(x0 + (x1 - x0) * k / 12, y0 + (y1 - y0) * k / 12, 1, C_GOLD);
  }
  text(x, y + h + 4, "money, 7 days", F_SMALL, FAINT);
}

static void card(int ox, int i) {
  const SrvPlayer& p = splayers[i];
  char a[20], b[20];
  if (!BIG) {
    server_head(ox + 12, 36, 56, i);
    if (p.online) { dot(ox + 66, 88, 6, RGB(10, 12, 16)); dot(ox + 66, 88, 4, C_GAME); }
    text_marquee(ox + 80, 30, 228, p.nick, F_TITLE, WHITE, millis());
    status_line(ox + 80, 56, p, 228);
    uint8_t st[7]; int n = card_stats(st, 7, true);
    const int xs[7] = { 80, 164, 240, 12, 80, 164, 240 }, ys[7] = { 74, 74, 74, 106, 106, 106, 106 };
    for (int k = 0; k < n; k++) {
      stat_value(a, p, st[k]);
      stat_block(ox + xs[k], ys[k], st[k] == ST_COUNT ? "K/D" : stat_label(st[k]), a, stat_color(st[k]));
    }
    today_pill(ox + 12, 141, 296, p);
    return;
  }
  // the 2.8" screen: bigger head, all 8 stats, and the money graph
  server_head(ox + 14, 34, 72, i);
  if (p.online) { dot(ox + 84, 104, 7, RGB(10, 12, 16)); dot(ox + 84, 104, 5, C_GAME); }
  text_marquee(ox + 98, 32, 110, p.nick, F_TITLE, WHITE, millis());
  status_line(ox + 98, 60, p, 110);
  if (p.have) { stat_text(a, ST_PLAYTIME, p.v[ST_PLAYTIME]); snprintf(b, sizeof(b), "%s played", a); text(ox + 98, 78, b, F_SMALL, DIM); }
  if (strcasecmp(p.nick, p.user)) text(ox + 98, 94, p.user, F_SMALL, FAINT);
  if (p.have) money_graph(ox + 216, 40, 90, 52, p);
  uint8_t s8[8]; int n = card_stats(s8, 8, false);
  for (int k = 0; k < n; k++) {
    int x = ox + 12 + (k % 4) * 75, y = 124 + (k / 4) * 42;
    rrect(x, y, 71, 37, 8, WHITE, 14);
    stat_value(a, p, s8[k]);
    stat_block(x + 7, y + 4, s8[k] == ST_COUNT ? "K/D" : stat_label(s8[k]), a, stat_color(s8[k]));
  }
  today_pill(ox + 12, 210, 296, p);
}

static void board(int ox, int bp) {
  uint8_t idx[SRV_MAX]; int n = nsplayers;
  for (int i = 0; i < n; i++) idx[i] = i;
  for (int i = 1; i < n; i++)                                     // highest first, players without stats last
    for (int j = i; j > 0; j--) {
      const SrvPlayer &a = splayers[idx[j - 1]], &b = splayers[idx[j]];
      bool swap = (!a.have && b.have) || (a.have == b.have && rank_value(b) > rank_value(a));
      if (!swap) break;
      uint8_t t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t;
    }
  for (int r = 0; r < ROWS; r++) {
    int k = bp * ROWS + r;
    if (k >= n) break;
    const SrvPlayer& p = splayers[idx[k]];
    int y = 31 + r * 33;
    char t[8]; sprintf(t, "#%d", k + 1);
    text(ox + 8, y + 7, t, F_BODY, k == 0 ? C_GOLD : DIM);
    server_head(ox + 40, y + 2, 26, idx[k]);
    if (srv_def().online) { dot(ox + 64, y + 26, 4, RGB(10, 12, 16)); dot(ox + 64, y + 26, 3, p.online ? C_GAME : C_OFF); }
    text_marquee(ox + 74, y + 1, 150, p.nick, F_BODY, WHITE, millis());
    char s[32];
    if (p.missing) strcpy(s, "not found");
    else if (!srv_def().online) { if (!p.have) strcpy(s, "loading"); else if (strcasecmp(p.nick, p.user)) strlcpy(s, p.user, sizeof(s)); else s[0] = 0; }
    else if (p.online) strcpy(s, "online"); else if (p.seen) { char ag[16]; format_ago(ag, p.seen); snprintf(s, sizeof(s), "seen %s", ag); } else strcpy(s, p.have ? "offline" : "loading");
    text(ox + 74, y + 17, s, F_SMALL, p.online ? C_GAME : FAINT);
    char v[20]; if (p.have) rank_text(v, p); else strcpy(v, "-");
    text_right(ox + SCR_W - 10, y + 7, v, F_BODY, C_GOLD);
    if (r < ROWS - 1 && k < n - 1) shade(ox + 74, y + 31, SCR_W - 84, 1, WHITE, 16);
  }
}

static void scene_status() {
  int oy = (SCR_H - 170) / 2;
  const char* a = "Loading players...";
  const char* b = "";
  char ip[48] = "";
  if (WiFi.status() == WL_CONNECTED) snprintf(ip, sizeof(ip), "http://%s", WiFi.localIP().toString().c_str());
  switch (srv_status) {
    case V_NO_WIFI:    a = "Connecting to Wi-Fi..."; break;
    case V_NO_KEY:     a = "Add your API key"; b = ip; break;
    case V_BAD_KEY:    a = "That API key didn't work"; b = "Check it on the settings page"; break;
    case V_NO_PLAYERS: a = "Add players to follow"; b = ip; break;
    case V_NET_ERROR:  a = "Can't reach the server"; b = net_diag; break;
    case V_LIMIT:      a = "Waiting for the hourly limit"; b = "Carries on by itself"; break;
  }
  int lost = 0;
  for (int i = 0; i < nsplayers; i++) lost += splayers[i].missing;
  if (srv_status == V_OK && nsplayers && lost == nsplayers) { a = "Players not found"; b = "Check the usernames"; }
  bool problem = srv_status == V_NO_KEY || srv_status == V_BAD_KEY || srv_status == V_NO_PLAYERS || srv_status == V_NET_ERROR || lost == nsplayers;
  if (problem) error_badge(160, oy + 66); else spinner(160, oy + 66, 16);
  text_center(160, oy + 96, a, F_BODY, WHITE);
  text_center(160, oy + 118, b, F_SMALL, DIM);
}

static void draw_page(int ox, int p) {
  if (is_board(p)) board(ox, p - nsplayers); else card(ox, p);
}
void server_scene() {
  draw_background();
  bool any = false;
  for (int i = 0; i < nsplayers; i++) any |= splayers[i].have;
  if (!any) { header(srv_def().name, C_PINK); scene_status(); return; }
  if (page >= total_pages()) page = 0;
  char h[40];
  if (is_board(page)) snprintf(h, sizeof(h), "Top  \xC2\xB7  %s", rank_label());
  else strlcpy(h, srv_def().name, sizeof(h));
  if (sliding) {                                                    // slide the old page out and the new one in
    float t = ease((millis() - slide_t0) / 400.0f);
    int d = (int)(SCR_W * t);
    draw_page(-d, prev_page);
    draw_page(SCR_W - d, page);
  } else draw_page(0, page);
  header(h, is_board(page) ? C_GOLD : C_PINK);
  page_dots();
}

static void next_page(int to = -1) {
  int n = total_pages();
  prev_page = page;
  page = to >= 0 ? to % n : (page + 1) % n;
  if (page != prev_page) { sliding = true; slide_t0 = millis(); }
  page_t0 = millis();
}
void server_ui_step(int b) {
  if (b == B_SHORT) next_page();
  else if (b == B_LONG) next_page(is_board(page) ? 0 : nsplayers);   // jump to the leaderboard and back
  uint32_t now = millis();
  if (now - page_t0 > cfg.srv_secs * 1000UL && !toast_showing()) next_page();
  if (sliding && now - slide_t0 > 420) sliding = false;
  Alert a;
  if (!toast_showing() && server_next_alert(a)) toast_show(a);
}
