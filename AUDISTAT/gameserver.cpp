// gameserver.cpp - see gameserver.h
#include "gameserver.h"
#include "net.h"
#include "settings.h"
#include "ui_kit.h"
#include <WiFi.h>
#include <LittleFS.h>
#ifdef ARDUINO
#include <miniz.h>                       // the ESP32's built-in decompressor (in ROM), for the heads
#else
#include <zlib.h>
#endif

SrvPlayer         splayers[SRV_MAX];
uint8_t           nsplayers;
volatile uint8_t  srv_status = V_LOADING;
volatile uint32_t srv_updated;
volatile uint16_t srv_got;
static SemaphoreHandle_t lock;
static volatile bool refresh_now;

void server_lock()   { if (lock) xSemaphoreTake(lock, portMAX_DELAY); }
void server_unlock() { if (lock) xSemaphoreGive(lock); }
void server_refresh_now() { refresh_now = true; }

// ---------------------------------------------------------------- the servers
static double num(JsonVariant v) {               // the API sends numbers as text
  if (v.is<const char*>()) return strtod(v.as<const char*>(), nullptr);
  return v | 0.0;
}

// DonutSMP: https://api.donutsmp.net/v1  (key from /api in-game, 250 requests a minute)
static int donut_get(const String& path, const String& key, JsonDocument& doc, JsonDocument& filter) {
  NetRequest r;
  r.what = "DonutSMP";
  r.url = "https://api.donutsmp.net/v1" + path;
  r.auth = "Bearer " + key;
  int code = net_json(r, doc, filter);
  if (code == 401 || code == 403) { r.auth = key; doc.clear(); code = net_json(r, doc, filter); }   // in case it wants the key on its own
  return code;
}
static int donut_fetch(SrvPlayer& p, const String& key) {
  JsonDocument filter, doc;
  filter["result"] = true;
  int code = donut_get(String("/stats/") + p.user, key, doc, filter);
  if (code != 200) return code;
  JsonObject s = doc["result"];
  srv_got = 0x3FF;
  p.v[ST_MONEY]    = num(s["money"]);
  p.v[ST_SHARDS]   = num(s["shards"]);
  p.v[ST_KILLS]    = num(s["kills"]);
  p.v[ST_DEATHS]   = num(s["deaths"]);
  p.v[ST_MOBS]     = num(s["mobs_killed"]);
  p.v[ST_PLACED]   = num(s["placed_blocks"]);
  p.v[ST_BROKEN]   = num(s["broken_blocks"]);
  p.v[ST_SOLD]     = num(s["money_made_from_sell"]);
  p.v[ST_SPENT]    = num(s["money_spent_on_shop"]);
  double pt = num(s["playtime"]);                            // turned into seconds, whatever unit it comes in
  p.v[ST_PLAYTIME] = pt > 1e8 ? pt / 1000 : pt;
  static bool logged;
  if (!logged) { logged = true; Serial.printf("[server] %s playtime as sent: %s\n", p.user, (const char*)(s["playtime"] | "?")); }

  // the lookup only knows players who are on right now
  doc.clear();
  int lc = donut_get(String("/lookup/") + p.user, key, doc, filter);
  JsonObject l = doc["result"];
  const char* where = l["location"] | "";
  p.online = lc == 200 && where[0];
  if (p.online) {
    strlcpy(p.where, where, sizeof(p.where));
    strlcpy(p.rank, l["rank"] | "", sizeof(p.rank));
  }
  return 200;
}

// DonutStats doesn't say what unit playtime is in. Seconds per unit:
#define DS_PLAYTIME_SECS 60

// DonutStats: https://donutstats.org/api/v1  (key from donutstats.org/account, 60 lookups an hour free)
static bool take(SrvPlayer& p, uint8_t stat, JsonVariant v) {   // a stat, if it was sent
  if (v.isNull()) return false;
  p.v[stat] = num(v); srv_got |= 1 << stat; return true;
}
static uint32_t iso_time(const char* t) {         // "2026-11-21T20:00:00.000Z" -> unix time
  int y, mo, d, h, mi, se;
  if (!t || sscanf(t, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6) return 0;
  if (mo <= 2) { y--; mo += 12; }                 // days since 1970 (from the civil calendar)
  long days = 365L * y + y / 4 - y / 100 + y / 400 + (153 * (mo - 3) + 2) / 5 + d - 719469;
  return days * 86400 + h * 3600 + mi * 60 + se;
}
static int ds_fetch(SrvPlayer& p, const String& key) {
  JsonDocument filter, doc;
  filter["found"] = true; filter["queued"] = true; filter["player"] = true; filter["error"] = true;
  NetRequest r;
  r.what = "DonutStats";
  r.url = String("https://donutstats.org/api/v1/player/") + p.user;
  r.auth = "Bearer " + key;
  int code = net_json(r, doc, filter);
  if (code == 404 || code == 400) { p.missing = true; return 200; }
  if (code != 200) return code;
  JsonObject pl = doc["player"];
  if (!(doc["found"] | true) || pl.isNull()) { p.missing = !(doc["queued"] | false); return p.have ? 200 : 202; }   // 202: asked for, not here yet
  p.missing = false;
  take(p, ST_MONEY, pl["money"]);
  take(p, ST_KILLS, pl["kills"]);
  take(p, ST_DEATHS, pl["deaths"]);
  take(p, ST_SHARDS, pl["shards"]);
  take(p, ST_MOBS, pl["mobsKilled"]) || take(p, ST_MOBS, pl["mobs_killed"]) || take(p, ST_MOBS, pl["mobs"]);
  take(p, ST_PLACED, pl["placedBlocks"]) || take(p, ST_PLACED, pl["placed_blocks"]) || take(p, ST_PLACED, pl["blocksPlaced"]);
  take(p, ST_BROKEN, pl["brokenBlocks"]) || take(p, ST_BROKEN, pl["broken_blocks"]) || take(p, ST_BROKEN, pl["blocksBroken"]);
  if (take(p, ST_PLAYTIME, pl["playtime"])) p.v[ST_PLAYTIME] *= DS_PLAYTIME_SECS;
  p.upd = iso_time(pl["updatedAt"] | "");
  static bool logged;
  if (!logged) { logged = true; String raw; serializeJson(pl, raw); Serial.printf("[server] DonutStats sent: %s\n", raw.c_str()); }
  return 200;
}

const GameServer SERVERS[] = {
  { "DonutSMP", "DonutSMP (DonutStats key)",
    "Make a free account at <a href=https://donutstats.org target=_blank>donutstats.org</a>, then make a key on "
    "<a href=https://donutstats.org/account target=_blank>donutstats.org/account</a> and paste it here.",
    1 << ST_MONEY | 1 << ST_KILLS | 1 << ST_DEATHS | 1 << ST_PLAYTIME | 1 << ST_MOBS | 1 << ST_PLACED | 1 << ST_BROKEN,
    false, 0, ds_fetch },
  { "DonutSMP", "DonutSMP (key from /api in the game)",
    "In the game on DonutSMP, type <b>/api</b> and copy the key it gives you.",
    0x3FF, true, 6000, donut_fetch },
};
const int NSERVERS = sizeof(SERVERS) / sizeof(SERVERS[0]);
const GameServer& srv_def() { return SERVERS[cfg.srv < NSERVERS ? cfg.srv : 0]; }
bool srv_has(uint8_t stat) {
  uint16_t m = srv_got ? srv_got : srv_def().stats;
  if (stat >= ST_COUNT) return (m & 1 << ST_KILLS) && (m & 1 << ST_DEATHS);
  return m & 1 << stat;
}

// ---------------------------------------------------------------- numbers
const char* stat_label(uint8_t s) {
  static const char* const L[ST_COUNT] = { "MONEY", "SHARDS", "KILLS", "DEATHS", "PLAYTIME", "MOBS", "PLACED", "BROKEN", "SOLD", "SPENT" };
  return s < ST_COUNT ? L[s] : "";
}
static void short_num(char* out, double v, const char* pre) {
  double a = fabs(v);
  const char* sg = v < 0 ? "-" : "";
  if (a >= 1e9)      sprintf(out, "%s%s%.1fB", sg, pre, a / 1e9);
  else if (a >= 1e6) sprintf(out, "%s%s%.1fM", sg, pre, a / 1e6);
  else if (a >= 1e4) sprintf(out, "%s%s%.1fK", sg, pre, a / 1e3);
  else               sprintf(out, "%s%s%.0f", sg, pre, a);
  char* dot = strstr(out, ".0");                               // 3.0M -> 3M
  if (dot && (dot[2] == 'B' || dot[2] == 'M' || dot[2] == 'K')) memmove(dot, dot + 2, strlen(dot + 2) + 1);
}
void stat_text(char* out, uint8_t s, double v, bool sign) {
  char t[24];
  if (s == ST_PLAYTIME) {
    uint32_t sec = (uint32_t)fabs(v), d = sec / 86400, h = sec % 86400 / 3600, m = sec % 3600 / 60;
    if (d) sprintf(t, "%ud %uh", (unsigned)d, (unsigned)h); else if (h) sprintf(t, "%uh %um", (unsigned)h, (unsigned)m); else sprintf(t, "%um", (unsigned)m);
  } else short_num(t, v, s == ST_MONEY || s == ST_SOLD || s == ST_SPENT ? "$" : "");
  if (sign && v > 0) sprintf(out, "+%s", t); else strcpy(out, t);
}
double kd(const SrvPlayer& p) { return p.v[ST_KILLS] / max(1.0, p.v[ST_DEATHS]); }
double stat_today(const SrvPlayer& p, uint8_t s) { return p.day ? p.v[s] - p.day0[s] : 0; }

// ---------------------------------------------------------------- heads (8 x 8 PNG from minotar.net)
static int inflate_mem(const uint8_t* src, size_t n, uint8_t* dst, size_t cap) {
#ifdef ARDUINO
  size_t got = tinfl_decompress_mem_to_mem(dst, cap, src, n, TINFL_FLAG_PARSE_ZLIB_HEADER);
  return got == TINFL_DECOMPRESS_MEM_TO_MEM_FAILED ? -1 : (int)got;
#else
  uLongf got = cap;
  return uncompress(dst, &got, src, n) == Z_OK ? (int)got : -1;
#endif
}
static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
// Just enough PNG for small heads: 8-bit RGB / RGBA, or a palette (1-8 bits).
// The working memory is borrowed only while a head loads (the fixed memory is full).
#define PNG_MAX  4096
#define IDAT_MAX 4096
#define RAW_MAX  (64 * (64 * 4 + 1))
struct HeadWork { uint8_t png[PNG_MAX], idat[IDAT_MAX], raw[RAW_MAX]; };
static bool png_to_head(HeadWork& wk, size_t len, uint16_t* out, int want) {
  const uint8_t* png = wk.png;
  if (len < 33 || memcmp(png, "\x89PNG", 4)) return false;
  int w = be32(png + 16), h = be32(png + 20), depth = png[24], type = png[25];
  if (w <= 0 || w > 64 || h <= 0 || h > 64 || png[28]) return false;   // no interlacing
  int ch = type == 2 ? 3 : type == 6 ? 4 : type == 3 ? 1 : 0;
  if (!ch || (type != 3 && depth != 8)) return false;
  uint8_t pal[256 * 3] = { 0 }, tr[256]; memset(tr, 255, sizeof(tr));
  uint8_t* idat = wk.idat;
  size_t nid = 0;
  for (size_t at = 8; at + 12 <= len; ) {
    uint32_t n = be32(png + at);
    const uint8_t* t = png + at + 4, *d = png + at + 8;
    if (at + 12 + n > len) return false;
    if (!memcmp(t, "PLTE", 4)) memcpy(pal, d, min<uint32_t>(n, sizeof(pal)));
    else if (!memcmp(t, "tRNS", 4)) memcpy(tr, d, min<uint32_t>(n, 256));
    else if (!memcmp(t, "IDAT", 4)) { if (nid + n > IDAT_MAX) return false; memcpy(idat + nid, d, n); nid += n; }
    else if (!memcmp(t, "IEND", 4)) break;
    at += 12 + n;
  }
  int bpp = type == 3 ? 1 : ch, stride = type == 3 ? (w * depth + 7) / 8 : w * ch;
  uint8_t* raw = wk.raw;
  if (inflate_mem(idat, nid, raw, RAW_MAX) < (stride + 1) * h) return false;
  for (int y = 0; y < h; y++) {                                  // undo the PNG row filters
    uint8_t* row = raw + y * (stride + 1) + 1, *up = y ? row - (stride + 1) : nullptr, f = row[-1];
    for (int i = 0; i < stride; i++) {
      int a = i >= bpp ? row[i - bpp] : 0, b = up ? up[i] : 0, c = up && i >= bpp ? up[i - bpp] : 0;
      if (f == 1) row[i] += a;
      else if (f == 2) row[i] += b;
      else if (f == 3) row[i] += (a + b) / 2;
      else if (f == 4) { int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c); row[i] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
    }
  }
  for (int y = 0; y < want; y++)                                  // shrink (or keep) to want x want
    for (int x = 0; x < want; x++) {
      int sx = x * w / want, sy = y * h / want;
      const uint8_t* row = raw + sy * (stride + 1) + 1;
      uint8_t r, g, b, a = 255;
      if (type == 3) {
        int bits = sx * depth, v = (row[bits / 8] >> (8 - depth - bits % 8)) & ((1 << depth) - 1);
        r = pal[v * 3]; g = pal[v * 3 + 1]; b = pal[v * 3 + 2]; a = tr[v];
      } else { const uint8_t* p = row + sx * ch; r = p[0]; g = p[1]; b = p[2]; if (ch == 4) a = p[3]; }
      if (a < 128) { r = g = b = 40; }                            // see-through bits: dark grey
      out[y * want + x] = RGB(r, g, b);
    }
  return true;
}
struct Buf { uint8_t* p; size_t n, cap; };
static bool sink(void* ctx, const uint8_t* d, size_t n) {
  Buf* b = (Buf*)ctx;
  if (b->n + n > b->cap) return false;
  memcpy(b->p + b->n, d, n); b->n += n; return true;
}
static bool load_head(SrvPlayer& p) {
  HeadWork* wk = (HeadWork*)malloc(sizeof(HeadWork));
  if (!wk) return false;                                          // low on memory: try again later
  const char* urls[] = { "https://minotar.net/helm/%s/8.png", "https://mc-heads.net/avatar/%s/8" };
  bool ok = false;
  for (const char* u : urls) {
    char url[96]; snprintf(url, sizeof(url), u, p.user);
    Buf b = { wk->png, 0, PNG_MAX };
    if (net_download(url, PNG_MAX, sink, &b) > 0) {
      uint16_t face[64];
      if (png_to_head(*wk, b.n, face, 8)) { server_lock(); memcpy(p.head, face, sizeof(face)); p.head_ok = true; server_unlock(); ok = true; break; }
    }
  }
  free(wk);
  return ok;
}
void server_head(int x, int y, int size, int idx) {
  int cell = size / 8, off = (size - cell * 8) / 2;
  if (idx < 0 || idx >= nsplayers || !splayers[idx].head_ok) {   // still loading: a plain head
    rrect(x, y, size, size, 3, RGB(58, 52, 70));
    return;
  }
  const uint16_t* h = splayers[idx].head;
  for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) fill(x + off + i * cell, y + off + j * cell, cell, cell, h[j * 8 + i]);
}

// ---------------------------------------------------------------- today and the last 7 days, kept across restarts
// /srvdays.bin: one record per player
struct DayRec { char user[17]; uint32_t day; float day0[ST_COUNT]; float hist[7]; };
static uint32_t today_key() {
  time_t t = now_unix(); if (!t) return 0;
  struct tm tm; localtime_r(&t, &tm);
  return (tm.tm_year + 1900) * 10000 + (tm.tm_mon + 1) * 100 + tm.tm_mday;
}
static void days_save() {
  File f = LittleFS.open("/srvdays.bin", "w");
  if (!f) return;
  for (int i = 0; i < nsplayers; i++) {
    DayRec r = {}; const SrvPlayer& p = splayers[i];
    strlcpy(r.user, p.user, sizeof(r.user)); r.day = p.day;
    for (int s = 0; s < ST_COUNT; s++) r.day0[s] = p.day0[s];
    memcpy(r.hist, p.hist, sizeof(r.hist));
    f.write((const uint8_t*)&r, sizeof(r));
  }
  f.close();
}
static void days_load() {
  File f = LittleFS.open("/srvdays.bin", "r");
  if (!f) return;
  DayRec r;
  while (f.read((uint8_t*)&r, sizeof(r)) == sizeof(r))
    for (int i = 0; i < nsplayers; i++)
      if (!strcasecmp(r.user, splayers[i].user)) {
        splayers[i].day = r.day;
        for (int s = 0; s < ST_COUNT; s++) splayers[i].day0[s] = r.day0[s];
        memcpy(splayers[i].hist, r.hist, sizeof(r.hist));
      }
  f.close();
}
static bool roll_day(SrvPlayer& p) {             // true when today's starting point changed
  uint32_t k = today_key();
  if (!k || p.day == k) return false;
  if (p.day) { memmove(p.hist, p.hist + 1, 6 * sizeof(float)); p.hist[6] = p.v[ST_MONEY]; }   // yesterday's money into the graph
  for (int s = 0; s < ST_COUNT; s++) p.day0[s] = p.v[s];
  p.day = k;
  return true;
}

// ---------------------------------------------------------------- pop-ups
static Alert queue[6];
static uint8_t qn;
static void alert(uint8_t kind, const SrvPlayer& p, const char* sub, const char* extra) {
  if (qn >= 6) return;
  Alert& a = queue[qn++];
  memset(&a, 0, sizeof(a));
  a.kind = kind;
  strlcpy(a.name, p.nick, sizeof(a.name));
  strlcpy(a.sub, sub, sizeof(a.sub));
  strlcpy(a.extra, extra, sizeof(a.extra));
  a.idx = &p - splayers;
}
bool server_next_alert(Alert& out) {
  server_lock();
  bool any = qn > 0;
  if (any) { out = queue[0]; memmove(queue, queue + 1, (--qn) * sizeof(Alert)); }
  server_unlock();
  return any;
}

// ---------------------------------------------------------------- the player list
static void parse_players() {
  nsplayers = 0;
  memset(splayers, 0, sizeof(splayers));
  String all = cfg.srv_players + "\n";
  int at = 0;
  while (at < (int)all.length() && nsplayers < SRV_MAX) {
    int nl = all.indexOf('\n', at);
    String line = all.substring(at, nl); at = nl + 1;
    line.replace("\r", ""); line.replace(",", " "); line.trim();
    if (!line.length()) continue;
    int sp = line.lastIndexOf(' ');
    String nick = sp > 0 ? line.substring(0, sp) : line, user = sp > 0 ? line.substring(sp + 1) : line;
    nick.trim(); user.trim();
    SrvPlayer& p = splayers[nsplayers++];
    strlcpy(p.nick, nick.c_str(), sizeof(p.nick));
    strlcpy(p.user, user.c_str(), sizeof(p.user));
  }
}

// ---------------------------------------------------------------- the background task
// Players are looked up one at a time, spread out so the key's hourly limit is never hit.
// After a start everyone is looked up straight away (so the screen fills), and the rest
// of the hour is paced to make up for it.
#define MIN_CYCLE_MS 45000UL                     // never look up the same player more often than this
static uint16_t per_hour() { return srv_def().per_hour ? srv_def().per_hour : max<uint16_t>(cfg.srv_rate, 10); }
static uint8_t burst_size() { return min<int>(nsplayers, per_hour() / 3); }
static uint32_t gap_ms() { return 3600000UL / (per_hour() - burst_size()) * 21 / 20; }   // 5% to spare
uint32_t srv_cycle_secs() { return max<uint32_t>(MIN_CYCLE_MS, gap_ms() * max<int>(nsplayers, 1)) / 1000; }
static void server_task(void*) {
  uint32_t next = 0;                             // millis() of the next lookup
  uint8_t burst = burst_size(), at = 0;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) { srv_status = V_NO_WIFI; delay(1000); continue; }
    if (!cfg.srv_key.length()) { srv_status = V_NO_KEY; delay(1000); continue; }
    if (!nsplayers) { srv_status = V_NO_PLAYERS; delay(1000); continue; }
    if (refresh_now) { refresh_now = false; next = 0; }
    int i = -1;                                   // the next player who's due
    for (int k = 0; k < nsplayers && i < 0; k++) {
      int j = (at + k) % nsplayers;
      if (!splayers[j].fetched || millis() - splayers[j].fetched >= MIN_CYCLE_MS) i = j;
    }
    if (i < 0 || (int32_t)(millis() - next) < 0) {
      for (int k = 0; k < nsplayers; k++)                       // spare time: fetch missing heads
        if (!splayers[k].head_ok && splayers[k].head_fail < 3) { if (!load_head(splayers[k])) splayers[k].head_fail++; break; }
      delay(200);
      continue;
    }
    at = (i + 1) % nsplayers;
    SrvPlayer p;
    server_lock(); p = splayers[i]; server_unlock();
    bool was_on = p.online, had = p.have;
    double kills_before = p.v[ST_KILLS];
    net_set_stage("%s: %s", srv_def().name, p.user);
    int code = srv_def().fetch(p, cfg.srv_key);
    p.fetched = millis() | 1;
    next = millis() + (burst ? (burst--, 300) : gap_ms());
    if (code == 401 || code == 403) { srv_status = V_BAD_KEY; next = millis() + 60000; continue; }
    if (code == 429) { srv_status = V_LIMIT; next = millis() + 5 * 60000UL; burst = 0; continue; }   // over the limit: wait it out
    if (code == 202) { server_lock(); splayers[i].fetched = p.fetched - MIN_CYCLE_MS + 20000; server_unlock(); continue; }   // look again soon
    if (code != 200) {
      if (srv_status != V_OK) srv_status = V_NET_ERROR;
      server_lock(); splayers[i].fetched = p.fetched - MIN_CYCLE_MS + 20000; server_unlock();
      continue;
    }
    srv_status = V_OK;
    bool new_day = false;
    if (!p.missing) {
      p.have = true;
      srv_updated = now_unix();
      if (p.online) p.seen = now_unix();
      new_day = roll_day(p);
      if (had) {
        char ex[24];
        if (!was_on && p.online && cfg.srv_al_on) { stat_text(ex, ST_MONEY, p.v[ST_MONEY]); alert(A_ONLINE, splayers[i], p.where[0] ? p.where : "came online", ex); }
        if (was_on && !p.online && cfg.srv_al_off) alert(A_OFFLINE, splayers[i], "went offline", "");
        int k = (int)(p.v[ST_KILLS] - kills_before);
        if (k > 0 && cfg.srv_al_kill) { char s[32]; snprintf(s, sizeof(s), "got %d kill%s", k, k == 1 ? "" : "s"); stat_text(ex, ST_KILLS, p.v[ST_KILLS]); strcat(ex, " total"); alert(A_PLAYING, splayers[i], s, ex); }
      }
    }
    server_lock(); splayers[i] = p; server_unlock();
    if (new_day) days_save();
  }
}

void server_start() {
  lock = xSemaphoreCreateMutex();
  parse_players();
  days_load();
  xTaskCreatePinnedToCore(server_task, "server", 20480, nullptr, 1, nullptr, 0);   // roomy: unpacking a head borrows ~11K of stack
}
