// spotify.cpp - see spotify.h
#include "spotify.h"
#include "settings.h"
#include "net.h"
#include "display.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <TJpg_Decoder.h>
#include <time.h>

NowPlaying np;
volatile uint8_t sp_status = SP_NEED_LOGIN;
uint16_t sp_accent;
volatile bool sp_have_accent;
uint16_t today_tracks;
uint32_t today_ms;
char sp_login_msg[96];

static SemaphoreHandle_t lock;
void sp_lock()   { if (lock) xSemaphoreTake(lock, portMAX_DELAY); }   // no lock when Spotify isn't running
void sp_unlock() { if (lock) xSemaphoreGive(lock); }

static uint16_t* art;                   // the picture on screen
static String access_token;             // short-lived (one hour)
static uint32_t access_until;           // millis()
static String pending;                  // a login waiting to be finished by the task
static volatile bool pending_set;
static char art_url[160];               // the picture we have (or are getting)

uint32_t sp_progress() {
  uint32_t p = np.progress_ms + (np.playing ? millis() - np.rx_at : 0);
  return np.duration_ms && p > np.duration_ms ? np.duration_ms : p;
}
const uint16_t* sp_art() { return art; }

// ---------------------------------------------------------------- SHA-256 (for the PKCE login)
static const uint32_t K[64] = {
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
static uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
static void sha256(const uint8_t* msg, size_t len, uint8_t out[32]) {
  uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
  size_t total = ((len + 9 + 63) / 64) * 64;
  for (size_t blk = 0; blk < total; blk += 64) {
    uint32_t w[64];
    for (int i = 0; i < 64; i++) {                       // message, then 0x80, zeros and the length in bits
      size_t k = blk + i;
      uint8_t b = k < len ? msg[k] : k == len ? 0x80 : 0;
      if (k >= total - 8) b = (uint8_t)(((uint64_t)len * 8) >> ((total - 1 - k) * 8));
      if (i % 4 == 0) w[i / 4] = 0;
      w[i / 4] |= (uint32_t)b << (24 - (i % 4) * 8);
    }
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; i++) {
      uint32_t t1 = hh + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
      uint32_t t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
      hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
  }
  for (int i = 0; i < 32; i++) out[i] = h[i / 4] >> (24 - (i % 4) * 8);
}
static String base64url(const uint8_t* d, size_t n) {
  static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  String o;
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = (uint32_t)d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    o += T[v >> 18 & 63]; o += T[v >> 12 & 63];
    if (i + 1 < n) o += T[v >> 6 & 63];
    if (i + 2 < n) o += T[v & 63];
  }
  return o;
}
static String urlencode(const String& s) {
  String o;
  for (char c : s) {
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') o += c;
    else { char b[4]; snprintf(b, sizeof(b), "%%%02X", (uint8_t)c); o += b; }
  }
  return o;
}

// ---------------------------------------------------------------- login
String sp_login_url() {
  static const char* CH = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
  String v;
  for (int i = 0; i < 64; i++) v += CH[esp_random() % 62];   // one-time secret, never leaves the display
  cfg.sp_verifier = v;
  cfg_save_login();
  uint8_t digest[32];
  sha256((const uint8_t*)v.c_str(), v.length(), digest);
  return "https://accounts.spotify.com/authorize?response_type=code&client_id=" + urlencode(cfg.sp_client) +
         "&scope=user-read-currently-playing%20user-read-playback-state&redirect_uri=" + urlencode(SP_REDIRECT) +
         "&code_challenge_method=S256&code_challenge=" + base64url(digest, 32);
}

void sp_submit(const String& pasted) {
  sp_lock();
  pending = pasted;
  pending.trim();
  sp_unlock();
  pending_set = true;
  strcpy(sp_login_msg, "Finishing the login...");
}

void sp_logout() {
  cfg.sp_refresh = "";
  cfg_save_login();
  access_token = "";
  sp_status = SP_NEED_LOGIN;
}

// Asks Spotify for tokens. Returns the HTTP code.
static int token_request(const String& form) {
  JsonDocument doc, filter;
  filter["access_token"] = true; filter["expires_in"] = true; filter["refresh_token"] = true;
  filter["error"] = true; filter["error_description"] = true;
  int code = net_json({ "Spotify login", "https://accounts.spotify.com/api/token", "", form }, doc, filter);
  if (code == 200) {
    access_token = doc["access_token"] | "";
    access_until = millis() + ((doc["expires_in"] | 3600) - 120) * 1000UL;
    const char* rt = doc["refresh_token"] | "";
    if (*rt && cfg.sp_refresh != rt) { cfg.sp_refresh = rt; cfg_save_login(); }   // Spotify can hand out a new one
  } else if (code == 400) {
    const char* why = doc["error_description"] | "";
    if (!*why) why = doc["error"] | "the login wasn't accepted";
    snprintf(sp_login_msg, sizeof(sp_login_msg), "Spotify said: %s. Press Log in again.", why);
  }
  return code;
}

static void finish_login() {
  pending_set = false;
  sp_lock();
  String p = pending;
  sp_unlock();
  if (p.indexOf("error=") >= 0) { strcpy(sp_login_msg, "The login was cancelled on Spotify. Try again."); return; }
  int k = p.indexOf("code=");
  String code = k >= 0 ? p.substring(k + 5) : p;           // the whole address, or just the code
  int amp = code.indexOf('&');
  if (amp >= 0) code = code.substring(0, amp);
  if (code.length() < 20) { strcpy(sp_login_msg, "That doesn't look like the right address. Copy the whole address bar."); return; }
  if (!cfg.sp_verifier.length()) { strcpy(sp_login_msg, "Press \"Log in with Spotify\" first, then paste the address."); return; }
  sp_status = SP_LOGGING_IN;
  int r = token_request("grant_type=authorization_code&code=" + urlencode(code) + "&redirect_uri=" + urlencode(SP_REDIRECT) +
                        "&client_id=" + urlencode(cfg.sp_client) + "&code_verifier=" + cfg.sp_verifier);
  if (r == 200) {
    cfg.sp_verifier = "";
    cfg_save_login();
    strcpy(sp_login_msg, "Logged in! Play something on Spotify.");
    sp_status = SP_LOADING;
  } else {
    if (r != 400) snprintf(sp_login_msg, sizeof(sp_login_msg), "Couldn't reach Spotify (%d). Try again in a moment.", r);
    sp_status = cfg.sp_refresh.length() ? SP_LOADING : SP_NEED_LOGIN;
  }
}

static bool refresh_access() {
  int r = token_request("grant_type=refresh_token&refresh_token=" + urlencode(cfg.sp_refresh) + "&client_id=" + urlencode(cfg.sp_client));
  if (r == 200) return true;
  if (r == 400) {                                          // login revoked or expired: ask for a new one
    cfg.sp_refresh = ""; cfg_save_login();
    sp_status = SP_NEED_LOGIN;
    strcpy(sp_login_msg, "Spotify ended the login. Please log in again.");
  } else sp_status = SP_NET_ERROR;
  return false;
}

// ---------------------------------------------------------------- album art
static File art_file;
static bool to_file(void*, const uint8_t* d, size_t n) { return art_file.write(d, n) == n; }

static uint16_t* dec_out;
static int dec_src;                                         // decoded size before shrinking to ART
static bool art_block(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* px) {
  for (int j = 0; j < h; j++) {
    int ty = (y + j) * ART / dec_src;
    if (ty >= ART) continue;
    for (int i = 0; i < w; i++) {
      int tx = (x + i) * ART / dec_src;
      if (tx < ART) dec_out[ty * ART + tx] = px[j * w + i];
    }
  }
  return true;
}

static void pick_accent(const uint16_t* px) {
  // the average of the colourful pixels, made bright enough to read on a dark screen
  uint32_t r = 0, g = 0, b = 0, n = 0;
  for (int i = 0; i < ART * ART; i += 7) {
    uint16_t c = px[i];
    int R = (c >> 11) << 3, G = ((c >> 5) & 63) << 2, B = (c & 31) << 3;
    int mx = max(R, max(G, B)), mn = min(R, min(G, B));
    if (mx - mn > 50 && mx > 60) { r += R; g += G; b += B; n++; }
  }
  if (n < 20) { sp_have_accent = false; return; }
  r /= n; g /= n; b /= n;
  uint32_t mx = max(r, max(g, b));
  if (mx < 200) { r = r * 200 / mx; g = g * 200 / mx; b = b * 200 / mx; }
  sp_accent = RGB(min<uint32_t>(r, 255), min<uint32_t>(g, 255), min<uint32_t>(b, 255));
  sp_have_accent = true;
}

static void load_art(const char* url) {
  strlcpy(art_url, url, sizeof(art_url));
  if (!*url) { sp_lock(); free(art); art = nullptr; sp_have_accent = false; sp_unlock(); return; }
  art_file = LittleFS.open("/art.jpg", "w");                // straight to flash: a 300 px picture is too big for memory
  if (!art_file) return;
  int n = net_download(url, 200000, to_file, nullptr);
  art_file.close();
  if (n <= 0) { Serial.printf("[spotify] album art didn't download (%d)\n", n); return; }
  uint16_t* fresh = (uint16_t*)malloc(ART * ART * 2);
  if (!fresh) return;
  memset(fresh, 0, ART * ART * 2);
  jpeg_lock();
  uint16_t w = 0, h = 0;
  TJpgDec.getFsJpgSize(&w, &h, "/art.jpg", LittleFS);
  uint8_t scale = 1;
  while (scale < 8 && w / (scale * 2) >= ART) scale *= 2;  // decode at the smallest size that's still sharp
  dec_out = fresh;
  dec_src = max(1, w / scale);
  TJpgDec.setJpgScale(scale);
  TJpgDec.setCallback(art_block);
  bool ok = w && TJpgDec.drawFsJpg(0, 0, "/art.jpg", LittleFS) == JDR_OK;
  TJpgDec.setJpgScale(1);
  jpeg_unlock();
  if (!ok) { free(fresh); return; }
  pick_accent(fresh);
  sp_lock();
  uint16_t* old = art;
  art = fresh;
  sp_unlock();
  free(old);
}

// ---------------------------------------------------------------- what's playing
static uint32_t stats_day;
static void count_listening(bool playing, uint32_t dt) {
  time_t t = time(nullptr);
  if (t > 1700000000) {
    struct tm tm; localtime_r(&t, &tm);
    uint32_t day = tm.tm_year * 400 + tm.tm_yday;
    if (day != stats_day) { stats_day = day; today_tracks = 0; today_ms = 0; }
  }
  if (playing) today_ms += dt;
}

// "What's playing?" is asked every few seconds, so it keeps one connection open to Spotify
// instead of setting up a new secure connection each time (that alone can take seconds).
uint32_t sp_poll_ms;                       // how long the last answer took
volatile uint32_t sp_last_ok;              // millis() of the last good answer
static int fails_in_a_row;
static int keepalive_get(const String& url, JsonDocument& doc, JsonDocument& filter, int* retry_after) {
  static WiFiClientSecure client;
  static HTTPClient http;
  static bool ready;
  if (!ready) { client.setInsecure(); client.setHandshakeTimeout(10); ready = true; }
  http.setReuse(true);
  http.setTimeout(8000);
  if (!http.begin(client, url)) return -1;
  http.addHeader("Authorization", "Bearer " + access_token);
  static const char* keys[] = { "Retry-After" };
  http.collectHeaders(keys, 1);
  int code = http.GET();
  if (code == 200) {
    String body = http.getString();                         // small: a few KB
    if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) code = NET_BAD_REPLY;
  }
  if (code == 429) *retry_after = http.header("Retry-After").toInt();
  http.end();
  if (code <= 0) client.stop();                             // start fresh next time
  return code;
}

// Returns false when the request didn't work
static bool poll() {
  JsonDocument doc, filter;
  filter["is_playing"] = true; filter["progress_ms"] = true; filter["currently_playing_type"] = true;
  filter["device"]["name"] = true;
  JsonObject it = filter["item"].to<JsonObject>();
  it["id"] = true; it["name"] = true; it["duration_ms"] = true;
  it["artists"][0]["name"] = true;
  it["album"]["name"] = true; it["album"]["images"][0]["url"] = true; it["album"]["images"][0]["width"] = true;
  it["show"]["name"] = true; it["images"][0]["url"] = true; it["images"][0]["width"] = true;
  const String url = "https://api.spotify.com/v1/me/player?additional_types=episode&market=from_token";
  uint32_t t0 = millis();
  int retry_after = 0;
  int code = keepalive_get(url, doc, filter, &retry_after);
  if (code <= 0 && code != NET_BAD_REPLY)                  // the quick way didn't get through: the careful way
    code = net_json({ "Now playing", url, "Bearer " + access_token, "" }, doc, filter);
  sp_poll_ms = millis() - t0;
  net_set_stage("Now playing: answer %d in %u ms", code, (unsigned)sp_poll_ms);
  if (code == 401) { access_until = 0; return true; }     // token ran out early: get a new one next time round
  if (code == 403) { sp_status = SP_DENIED; return false; }
  if (code == 429) {                                       // Spotify asks us to slow down: wait exactly as long as it says
    delay(constrain(retry_after, 2, 60) * 1000UL);
    return false;
  }
  if (code != 200 && code != 204) { if (++fails_in_a_row >= 3) sp_status = SP_NET_ERROR; return false; }
  fails_in_a_row = 0;
  sp_last_ok = millis();

  static uint32_t last_poll;
  uint32_t now = millis();
  count_listening(np.playing, last_poll ? now - last_poll : 0);
  last_poll = now;

  const char* img = "";
  sp_lock();
  if (code == 204 || doc["item"].isNull()) {               // nothing playing at all
    np.playing = false;
    np.progress_ms = sp_progress();
    np.rx_at = now;
  } else {
    JsonObject item = doc["item"];
    const char* id = item["id"] | "";
    bool fresh = strcmp(id, np.id) != 0;
    if (fresh && (doc["is_playing"] | false)) today_tracks++;
    np.active = true;
    np.playing = doc["is_playing"] | false;
    np.episode = strcmp(doc["currently_playing_type"] | "", "episode") == 0;
    strlcpy(np.id, id, sizeof(np.id));
    strlcpy(np.title, item["name"] | "", sizeof(np.title));
    strlcpy(np.artist, np.episode ? (item["show"]["name"] | "") : (item["artists"][0]["name"] | ""), sizeof(np.artist));
    strlcpy(np.album, np.episode ? "" : (item["album"]["name"] | ""), sizeof(np.album));
    strlcpy(np.device, doc["device"]["name"] | "", sizeof(np.device));
    np.duration_ms = item["duration_ms"] | 0;
    np.progress_ms = doc["progress_ms"] | 0;
    np.rx_at = now;
    // the picture closest to 300 px wide
    JsonArray imgs = np.episode ? item["images"].as<JsonArray>() : item["album"]["images"].as<JsonArray>();
    int best = 1 << 30;
    for (JsonObject im : imgs) {
      int d = abs((im["width"] | 300) - 300);
      if (d < best) { best = d; img = im["url"] | ""; }
    }
  }
  sp_status = SP_OK;
  sp_unlock();
  if (*img && strcmp(img, art_url)) load_art(img);
  return true;
}

// ---------------------------------------------------------------- the task
static void spotify_task(void*) {
  bool ever_connected = false;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) { if (ever_connected) sp_status = SP_NO_WIFI; delay(500); continue; }
    ever_connected = true;
    if (pending_set) { finish_login(); continue; }
    if (!cfg.sp_refresh.length()) { if (sp_status != SP_LOGGING_IN) sp_status = SP_NEED_LOGIN; delay(300); continue; }
    if (sp_status == SP_NEED_LOGIN || sp_status == SP_NO_WIFI) sp_status = SP_LOADING;
    if (!access_token.length() || (int32_t)(millis() - access_until) > 0) {
      if (!refresh_access()) { delay(sp_status == SP_NEED_LOGIN ? 300 : 15000); continue; }
    }
    bool ok = poll();
    // every 3 s while music plays, more slowly when it doesn't (and very slowly after a long quiet spell);
    // sooner when a song is about to end, so the next one shows straight away
    static uint32_t last_playing;
    if (np.playing) last_playing = millis();
    uint32_t wait = np.playing ? 3000 : millis() - last_playing > 600000 ? 10000 : 4000;
    if (np.playing && np.duration_ms && sp_progress() + wait > np.duration_ms) wait = max<uint32_t>(600, np.duration_ms - sp_progress() + 600);
    if (!ok) wait = sp_status == SP_DENIED ? 30000 : sp_status == SP_NET_ERROR ? 5000 : 1000;
    for (uint32_t t = 0; t < wait && !pending_set; t += 100) delay(100);
  }
}

void spotify_start() {
  lock = xSemaphoreCreateMutex();
  if (cfg.sp_refresh.length()) sp_status = SP_LOADING;
  xTaskCreatePinnedToCore(spotify_task, "spotify", 16384, nullptr, 1, nullptr, 0);
}
