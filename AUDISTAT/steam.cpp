// steam.cpp - Steam Web API client, friend tracking and avatar cache.
//
// Everything here runs in its own task on core 0. The screen code reads the
// results under a lock, so it can keep animating while downloads happen.
#include "steam.h"
#include "display.h"
#include "settings.h"
#include "net.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <TJpg_Decoder.h>
#include <time.h>

Friend*  friends;
uint16_t nfriends;
uint16_t order[MAX_FRIENDS];
static size_t friends_cap = 1;
uint16_t norder;
uint16_t recent[8];
uint8_t  nrecent;
uint16_t counts[4];
volatile uint8_t  steam_status = S_LOADING;
volatile uint32_t last_update;
volatile bool     have_data;

static SemaphoreHandle_t lock;
static volatile bool refresh_now;
static bool first_load = true;

void steam_lock()   { if (lock) xSemaphoreTake(lock, portMAX_DELAY); }   // no lock when Steam isn't running
void steam_unlock() { if (lock) xSemaphoreGive(lock); }
void steam_refresh_now() { refresh_now = true; }

uint32_t now_unix() { time_t t = time(nullptr); return t > 1700000000 ? (uint32_t)t : 0; }

const char* state_name(uint8_t s) {
  switch (s) {
    case 1: return "Online";
    case 2: return "Busy";
    case 3: return "Away";
    case 4: return "Snooze";
    case 5: return "Looking to trade";
    case 6: return "Looking to play";
  }
  return "Offline";
}
void format_duration(char* out, uint32_t s) {
  if (s < 60) strcpy(out, "just now");
  else if (s < 3600) sprintf(out, "%um", (unsigned)(s / 60));
  else if (s < 86400) sprintf(out, "%uh %um", (unsigned)(s / 3600), (unsigned)(s / 60 % 60));
  else sprintf(out, "%ud %uh", (unsigned)(s / 86400), (unsigned)(s / 3600 % 24));
}
void format_ago(char* out, uint32_t then) {
  uint32_t now = now_unix();
  if (!now || !then || then > now) { strcpy(out, "a while ago"); return; }
  uint32_t s = now - then;
  if (s < 60) strcpy(out, "just now");
  else if (s < 3600) sprintf(out, "%um ago", (unsigned)(s / 60));
  else if (s < 86400) sprintf(out, "%uh ago", (unsigned)(s / 3600));
  else if (s < 86400 * 60) sprintf(out, "%ud ago", (unsigned)(s / 86400));
  else strcpy(out, "long ago");
}

// ---------------------------------------------------------------- alerts
static Alert alerts[8];
static uint8_t a_head, a_count;

static void push_alert(uint8_t kind, const Friend& f, const char* sub, const char* extra) {
  switch (kind) {
    case A_ONLINE:  if (!cfg.al_online) return; break;
    case A_PLAYING: case A_SWITCHED: if (!cfg.al_play) return; break;
    case A_STOPPED: if (!cfg.al_stop) return; break;
    case A_OFFLINE: if (!cfg.al_offline) return; break;
  }
  if (a_count == 8) { a_head = (a_head + 1) % 8; a_count--; }       // drop the oldest
  Alert& a = alerts[(a_head + a_count++) % 8];
  a.kind = kind;
  strlcpy(a.name, f.name, sizeof(a.name));
  strlcpy(a.sub, sub, sizeof(a.sub));
  strlcpy(a.extra, extra ? extra : "", sizeof(a.extra));
  a.idx = &f - friends;
}
bool steam_next_alert(Alert& out) {
  steam_lock();
  bool ok = a_count > 0;
  if (ok) { out = alerts[a_head]; a_head = (a_head + 1) % 8; a_count--; }
  steam_unlock();
  return ok;
}

// ---------------------------------------------------------------- HTTP
static const char* API = "https://api.steampowered.com/ISteamUser/";


// ---------------------------------------------------------------- resolve the user's profile
static bool all_digits(const String& s) { for (char c : s) if (!isdigit(c)) return false; return s.length() > 0; }

static bool resolve_profile() {
  String p = cfg.profile;
  p.trim();
  while (p.endsWith("/")) p.remove(p.length() - 1);
  int k = p.indexOf("/profiles/");
  if (k >= 0) p = p.substring(k + 10);
  if (all_digits(p) && p.length() == 17) { cfg.steamid = p; cfg_save(); return true; }
  k = p.indexOf("/id/");
  if (k >= 0) p = p.substring(k + 4);
  JsonDocument doc, filter;
  filter["response"] = true;
  int code = net_json({ "Finding your profile", String(API) + "ResolveVanityURL/v1/?key=" + cfg.key + "&vanityurl=" + p, "", "" }, doc, filter);
  if (code == 403 || code == 401) { steam_status = S_BAD_KEY; return false; }
  const char* id = doc["response"]["steamid"] | "";
  if (code != 200 || (doc["response"]["success"] | 0) != 1 || !*id) { steam_status = code == 200 ? S_BAD_ID : S_NET_ERROR; return false; }
  cfg.steamid = id;
  cfg_save();
  return true;
}

// ---------------------------------------------------------------- friend list
static void relink_slots();
static void rebuild_order();

static bool load_friend_list() {
  JsonDocument doc, filter;
  filter["friendslist"]["friends"][0]["steamid"] = true;
  int code = net_json({ "Friend list", String(API) + "GetFriendList/v1/?relationship=friend&key=" + cfg.key + "&steamid=" + cfg.steamid, "", "" }, doc, filter);
  if (code == 401) { steam_status = S_PRIVATE; return false; }
  if (code == 403) { steam_status = S_BAD_KEY; return false; }
  if (code != 200) { steam_status = S_NET_ERROR; return false; }
  JsonArray list = doc["friendslist"]["friends"];
  // Just the IDs first (8 bytes each), so no second big copy of the friend table is needed
  size_t n = min((size_t)list.size(), (size_t)MAX_FRIENDS);
  uint64_t* ids = (uint64_t*)malloc(max(n, (size_t)1) * sizeof(uint64_t));
  if (!ids) { net_set_stage("Friend list: out of memory"); return false; }
  size_t k = 0;
  for (JsonObject f : list) { if (k >= n) break; ids[k++] = strtoull(f["steamid"] | "0", nullptr, 10); }
  doc.clear();
  steam_lock();
  if (k > friends_cap) {                // only as much room as there are friends (memory is precious)
    Friend* bigger = (Friend*)realloc(friends, k * sizeof(Friend));
    if (bigger) { friends = bigger; friends_cap = k; } else k = friends_cap;
  }
  uint16_t keep = 0;                    // drop people who are no longer friends, keeping what we know about the rest
  for (uint16_t i = 0; i < nfriends; i++) {
    bool still = false;
    for (size_t j = 0; j < k && !still; j++) still = ids[j] == friends[i].id;
    if (still) friends[keep++] = friends[i];
  }
  for (size_t j = 0; j < k && keep < friends_cap; j++) {     // then add new friends
    bool known = false;
    for (uint16_t i = 0; i < keep && !known; i++) known = friends[i].id == ids[j];
    if (!known) { Friend nf = {}; nf.id = ids[j]; nf.slot = -1; nf.group = G_OFFLINE; friends[keep++] = nf; }
  }
  nfriends = keep;
  relink_slots();                       // friends may have moved: keep pictures matched
  rebuild_order();
  steam_unlock();
  free(ids);
  return true;
}

// ---------------------------------------------------------------- statuses
static uint8_t group_of(uint8_t state, const char* game) {
  if (*game) return G_PLAYING;
  if (state == 0) return G_OFFLINE;
  if (state == 3 || state == 4) return G_AWAY;
  return G_ONLINE;
}

static void merge_player(JsonObject p) {
  uint64_t id = strtoull(p["steamid"] | "0", nullptr, 10);
  Friend* f = nullptr;
  for (uint16_t i = 0; i < nfriends; i++) if (friends[i].id == id) { f = &friends[i]; break; }
  if (!f) return;
  const char* game = p["gameextrainfo"] | "";
  uint8_t state = p["personastate"] | 0;
  uint8_t group = group_of(state, game);
  uint32_t now = now_unix();

  if (!first_load && f->name[0]) {
    bool was_on = f->group != G_OFFLINE, is_on = group != G_OFFLINE;
    char extra[24] = "";
    if (f->game[0] && f->since && now) { char d[16]; format_duration(d, now - f->since); snprintf(extra, sizeof(extra), "played %s", d); }
    if (!was_on && is_on) {
      if (*game) push_alert(A_PLAYING, *f, game, nullptr); else push_alert(A_ONLINE, *f, state_name(state), nullptr);
      f->since = now;
    } else if (was_on && !is_on) {
      if (f->game[0]) push_alert(A_STOPPED, *f, f->game, extra);
      else push_alert(A_OFFLINE, *f, "Went offline", nullptr);
      f->since = 0;
    } else if (!f->game[0] && *game) {
      push_alert(A_PLAYING, *f, game, nullptr); f->since = now;
    } else if (f->game[0] && !*game) {
      push_alert(A_STOPPED, *f, f->game, extra); f->since = now;
    } else if (f->game[0] && *game && strcmp(f->game, game)) {
      push_alert(A_SWITCHED, *f, game, nullptr); f->since = now;
    }
  }
  strlcpy(f->name, p["personaname"] | "?", sizeof(f->name));
  strlcpy(f->game, game, sizeof(f->game));
  char hb[41];
  const char* h = p["avatarhash"] | "";
  if (!*h) {                                             // older replies: take it from the picture's address
    const char* u = p["avatar"] | "";
    const char* s = strrchr(u, '/');
    strlcpy(hb, s ? s + 1 : "", sizeof(hb));
    char* dot = strchr(hb, '.'); if (dot) *dot = 0;
    h = hb;
  }
  if (strcmp(h, f->avhash)) { strlcpy(f->avhash, h, sizeof(f->avhash)); f->slot = -1; f->avfail = 0; }
  f->state = state;
  f->group = group;
  f->lastoff = p["lastlogoff"] | 0;
}

static int cmp_name(const Friend& a, const Friend& b) { return strcasecmp(a.name, b.name); }

static void rebuild_order() {
  norder = 0;
  memset(counts, 0, sizeof(counts));
  for (uint16_t i = 0; i < nfriends; i++) {
    counts[friends[i].group]++;
    if (friends[i].group != G_OFFLINE) order[norder++] = i;
  }
  // playing first, then online, then away; alphabetical inside each group
  for (uint16_t i = 1; i < norder; i++)
    for (uint16_t j = i; j > 0; j--) {
      const Friend &a = friends[order[j - 1]], &b = friends[order[j]];
      if (a.group < b.group || (a.group == b.group && cmp_name(a, b) <= 0)) break;
      uint16_t t = order[j]; order[j] = order[j - 1]; order[j - 1] = t;
    }
  nrecent = 0;                                     // the 8 most recently seen offline friends
  for (uint16_t i = 0; i < nfriends; i++) {
    const Friend& f = friends[i];
    if (f.group != G_OFFLINE || !f.lastoff || !f.name[0]) continue;
    int pos = nrecent;
    while (pos > 0 && friends[recent[pos - 1]].lastoff < f.lastoff) pos--;
    if (pos >= 8) continue;
    for (int k = nrecent < 8 ? nrecent : 7; k > pos; k--) recent[k] = recent[k - 1];
    recent[pos] = i;
    if (nrecent < 8) nrecent++;
  }
}

static bool load_statuses() {
  const uint16_t BATCH = 25;            // small batches keep each reply small enough for this board's memory
  for (uint16_t start = 0; start < nfriends; start += BATCH) {
    String ids;
    steam_lock();
    for (uint16_t i = start; i < nfriends && i < start + BATCH; i++) {
      char b[24]; sprintf(b, "%llu,", (unsigned long long)friends[i].id); ids += b;
    }
    steam_unlock();
    JsonDocument doc, filter;
    static const char* const fields[] = { "steamid", "personaname", "personastate", "gameextrainfo", "avatarhash", "avatar", "lastlogoff" };
    for (const char* k : fields) filter["response"]["players"][0][k] = true;
    int code = net_json({ "Friend statuses", String(API) + "GetPlayerSummaries/v2/?key=" + cfg.key + "&steamids=" + ids, "", "" }, doc, filter);
    if (code == 403 || code == 401) { steam_status = S_BAD_KEY; return false; }
    if (code != 200) { steam_status = S_NET_ERROR; return false; }
    steam_lock();
    for (JsonObject p : doc["response"]["players"].as<JsonArray>()) merge_player(p);
    steam_unlock();
  }
  steam_lock();
  rebuild_order();
  first_load = false;
  have_data = true;
  last_update = now_unix();
  steam_status = S_OK;
  steam_unlock();
  return true;
}

// ---------------------------------------------------------------- avatars
#define MAX_SLOTS 40
static uint16_t* slots[MAX_SLOTS];
static int16_t   slot_owner[MAX_SLOTS];
static uint32_t  slot_used[MAX_SLOTS];
static uint8_t   nslots;
static uint16_t* big_px;                 // only exists while the spotlight view is showing
static uint32_t  big_asked_at;
static volatile int16_t big_ready = -1, big_wanted = -1;

static uint16_t* dec_out;               // where the JPEG decoder writes
static int dec_w, dec_h;
static bool jpeg_block(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* px) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      if (x + i < dec_w && y + j < dec_h) dec_out[(y + j) * dec_w + x + i] = px[j * w + i];
  return true;
}

struct Buf { uint8_t* p; int n, max; };
static bool to_buf(void* ctx, const uint8_t* d, size_t n) {
  Buf* b = (Buf*)ctx;
  if (b->n + (int)n > b->max) return false;
  memcpy(b->p + b->n, d, n); b->n += n;
  return true;
}

char pic_info[48] = "none tried yet";
int pictures_loaded() { int n = 0; for (int s = 0; s < nslots; s++) if (slot_owner[s] >= 0) n++; return n; }
int pictures_known() { int n = 0; for (uint16_t i = 0; i < nfriends; i++) if (friends[i].avhash[0]) n++; return n; }

// Downloads a profile picture and decodes it to w x h pixels
static bool fetch_avatar(const char* hash, const char* suffix, uint16_t* out, int w, int h) {
  const int JPG_MAX = 9000;              // Steam's small pictures are ~1-2 KB, the medium ones ~3-5 KB
  char url[96];
  snprintf(url, sizeof(url), "https://avatars.steamstatic.com/%s%s.jpg", hash, suffix);
  uint8_t* jpg = (uint8_t*)malloc(JPG_MAX);
  if (!jpg) return false;
  bool ok = false;
  Buf b{ jpg, 0, JPG_MAX };
  int len = net_download(url, JPG_MAX, to_buf, &b);
  uint16_t* tmp = len > 0 ? (uint16_t*)malloc(w * h * 2) : nullptr;
  if (tmp) {
    jpeg_lock();                                         // the decoder is shared with the background loader
    dec_out = tmp; dec_w = w; dec_h = h;
    memset(tmp, 0, w * h * 2);
    TJpgDec.setJpgScale(1);
    TJpgDec.setCallback(jpeg_block);
    ok = TJpgDec.drawJpg(0, 0, jpg, len) == JDR_OK;
    jpeg_unlock();
    if (ok) { steam_lock(); memcpy(out, tmp, w * h * 2); steam_unlock(); }
  }
  if (len <= 0) snprintf(pic_info, sizeof(pic_info), "download failed (%d)", len);
  else if (!ok) snprintf(pic_info, sizeof(pic_info), "got %d bytes but couldn't decode", len);
  else snprintf(pic_info, sizeof(pic_info), "ok");
  Serial.printf("[steam] picture %s%s: %s\n", hash, suffix, pic_info);
  free(tmp); free(jpg);
  return ok;
}

static void relink_slots() {
  for (int s = 0; s < nslots; s++) slot_owner[s] = -1;
  for (uint16_t i = 0; i < nfriends; i++) {
    int8_t s = friends[i].slot;
    if (s >= 0 && s < nslots && slot_owner[s] < 0) slot_owner[s] = i; else friends[i].slot = -1;
  }
}

static uint32_t shown_at[MAX_FRIENDS];   // when the screen last wanted each friend's picture
static uint32_t soon_at[MAX_FRIENDS];    // ...and when it said it'll want it on the next page
void avatar_soon(const Friend& f) {
  size_t i = &f - friends;
  if (i < MAX_FRIENDS) soon_at[i] = millis();
  if (f.slot >= 0 && f.slot < nslots) slot_used[f.slot] = millis();   // keep it, it's about to be shown
}
const uint16_t* avatar_of(const Friend& f) {
  size_t i = &f - friends;
  if (i < MAX_FRIENDS) shown_at[i] = millis();
  if (f.slot < 0 || f.slot >= nslots) return nullptr;
  slot_used[f.slot] = millis();
  return slots[f.slot];
}
static int16_t big_failed = -1;
void steam_want_big(int16_t idx) { big_asked_at = millis(); if (idx != big_ready && idx != big_failed) big_wanted = idx; }
const uint16_t* big_avatar(int16_t idx) { return big_ready == idx && idx >= 0 && big_px ? big_px : nullptr; }

static int pick_slot() {
  // more pictures while there's memory to spare, always leaving room for a secure connection
  if (nslots < 20 && ESP.getFreeHeap() > 85000 && ESP.getMaxAllocHeap() > 30000) {
    uint16_t* p = (uint16_t*)malloc(AV_SIZE * AV_SIZE * 2);
    if (p) { slots[nslots] = p; slot_owner[nslots] = -1; return nslots++; }
  }
  int best = -1;                                        // reuse the least recently shown...
  for (int i = 0; i < nslots; i++)
    if (slot_owner[i] < 0) return i;
    else if (best < 0 || slot_used[i] < slot_used[best]) best = i;
  if (best >= 0 && millis() - slot_used[best] < 2500) return -1;   // ...but never one that's on screen
  return best;
}

// Loads a few missing avatars: current online friends first, then "recently online"
static uint32_t avatar_pause_until;
static void load_avatars() {
  if (big_px && millis() - big_asked_at > 4000) {        // spotlight closed: give the memory back
    steam_lock(); big_ready = big_failed = -1; free(big_px); big_px = nullptr; steam_unlock();
  }
  if ((int32_t)(millis() - avatar_pause_until) < 0) return;
  for (int done = 0; done < 6; done++) {
    int16_t want = -1;
    steam_lock();
    // pictures the screen is asking for right now first, then others while there are empty places
    bool spare = false;
    for (int s2 = 0; s2 < nslots && !spare; s2++) spare = slot_owner[s2] < 0;
    for (int pass = 0; pass < 3 && want < 0; pass++)
      for (uint16_t k = 0; k < norder + nrecent && want < 0; k++) {
        uint16_t i = k < norder ? order[k] : recent[k - norder];
        bool on_screen = millis() - shown_at[i] < 1500, next_page = millis() - soon_at[i] < 1500;
        bool ask = pass == 0 ? on_screen : pass == 1 ? next_page : spare;
        if (friends[i].slot < 0 && friends[i].avhash[0] && friends[i].avfail < 3 && ask) want = i;
      }
    char hash[41];
    if (want >= 0) strcpy(hash, friends[want].avhash);
    steam_unlock();
    if (want < 0 || big_wanted >= 0) break;
    int s = pick_slot();
    if (s < 0) break;
    steam_lock();
    if (slot_owner[s] >= 0 && slot_owner[s] < nfriends) friends[slot_owner[s]].slot = -1;
    slot_owner[s] = -1;
    steam_unlock();
    if (!fetch_avatar(hash, "", slots[s], AV_SIZE, AV_SIZE)) {
      steam_lock(); if (want < nfriends) friends[want].avfail++; steam_unlock();
      avatar_pause_until = millis() + 15000;            // try again a bit later, not in a tight loop
      break;
    }
    steam_lock();
    slot_owner[s] = want; slot_used[s] = millis();
    friends[want].slot = s; friends[want].avfail = 0;
    steam_unlock();
  }
  if (big_wanted >= 0) {
    int16_t idx = big_wanted;
    char hash[41];
    steam_lock(); strcpy(hash, idx < nfriends ? friends[idx].avhash : ""); steam_unlock();
    if (!big_px) big_px = (uint16_t*)malloc(BIG_AV * BIG_AV * 2);
    if (hash[0] && big_px && fetch_avatar(hash, "_medium", big_px, BIG_AV, BIG_AV)) big_ready = idx;
    else big_failed = idx;                               // the small picture is shown instead
    if (big_wanted == idx) big_wanted = -1;
  }
}

// ---------------------------------------------------------------- the task
static void steam_task(void*) {
  uint32_t last_list = 0, last_status = 0;
  bool ever_connected = false;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) { steam_status = ever_connected ? S_NO_WIFI : S_LOADING; delay(500); continue; }
    ever_connected = true;
    if (steam_status == S_NO_WIFI) steam_status = have_data ? S_OK : S_LOADING;

    if (cfg.steamid.length() != 17 && !resolve_profile()) { delay(30000); continue; }
    if (net_last_code == 429) { delay(60000); net_last_code = 0; }    // Steam asked us to slow down

    uint32_t ms = millis();
    bool due = refresh_now || !have_data || ms - last_status > 60000;
    if (due && (!nfriends || ms - last_list > 15 * 60000UL || !have_data)) {
      if (load_friend_list()) last_list = ms;
      else { delay(15000); continue; }
    }
    if (due) {
      refresh_now = false;
      last_status = ms;
      if (!load_statuses()) { delay(10000); continue; }
    }
    load_avatars();
    delay(250);
  }
}

void steam_start() {
  lock = xSemaphoreCreateMutex();
  friends = (Friend*)calloc(1, sizeof(Friend));      // grows to fit once the friend list arrives
  // Room for 8 profile pictures (two pages) is set aside right at the start, before memory gets
  // broken up, so pictures always have a place. More are added later if there's memory to spare.
  // With the buttons' Bluetooth running there's less memory to go round, so keep one page's worth.
  int keep = has_touch() ? 14 : 8;                            // two pages' worth (6 a page on the 2.8" screen)
  for (int i = 0; i < keep; i++) {
    uint16_t* p = (uint16_t*)malloc(AV_SIZE * AV_SIZE * 2);
    if (!p) break;
    slots[nslots] = p; slot_owner[nslots] = -1; slot_used[nslots] = 0; nslots++;
  }
  TJpgDec.setSwapBytes(false);
  xTaskCreatePinnedToCore(steam_task, "steam", 16384, nullptr, 1, nullptr, 0);
}
