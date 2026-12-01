// deck.cpp - the button screen: layout, drawing, touch and running the buttons.
#include "deck.h"
#include "keys.h"
#include "display.h"
#include "ui_kit.h"
#include "spotify.h"
#include "ui.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "store.h"

volatile bool deck_changed;
static DeckKey   keys[DECK_KEYS];        // just the page on screen; the rest stay in /deck.json
static DeckStyle style;
static uint8_t   npages = 1, page;
static bool      showing, dirty;
static uint32_t  last_touch, flash_until, last_draw;
static int8_t    pressed = -1, flashed = -1;

// ---------------------------------------------------------------- icons
// Each icon is a few simple shapes on a 32 x 32 grid around its centre:
//   R x,y,w,h,r  rounded box        B ...  the same, cut out (button colour)
//   C x,y,r      circle             D ...  the same, cut out
//   A x,y,r,t,from,to  ring arc (from/to in hundredths of a turn, clockwise from 12)
//   T x0,y0,x1,y1,x2,y2  triangle    L x0,y0,x1,y1,w  thick line
#define SPEAKER "R-13,-4,6,8,1;T-8,-4,1,-11,1,11;T-8,-4,1,11,-8,4"
#define MIC "R-5,-13,10,17,5;A0,-3,10,2,25,75;R-1,7,2,5,0;R-6,11,12,2,1"
const char* const ICON_SHAPES[NICONS] = {
  "",
  "T-11,-10,-11,10,3,0;R5,-9,3,18,0;R11,-9,3,18,0",                              // play / pause
  "T-12,-9,-12,9,-1,0;T-1,-9,-1,9,10,0;R10,-9,3,18,0",                           // next
  "T12,-9,12,9,1,0;T1,-9,1,9,-10,0;R-13,-9,3,18,0",                              // previous
  SPEAKER ";R5,-1,9,3,0;R8,-4,3,9,0",                                            // volume up
  SPEAKER ";R5,-1,9,3,0",                                                        // volume down
  SPEAKER ";L5,-5,13,5,2;L5,5,13,-5,2",                                          // mute
  MIC,                                                                           // microphone
  MIC ";L-11,-12,11,12,2",                                                       // microphone off
  "A0,2,12,3,75,100;A0,2,12,3,0,25;R-14,1,6,11,2;R8,1,6,11,2",                   // headphones
  "R-14,-7,19,14,3;T5,0,14,-7,14,7",                                             // camera
  "C0,0,10",                                                                     // record
  "R-14,-11,28,18,2;B-12,-9,24,14,1;R-1,7,3,5,0;R-7,11,14,2,1",                  // screen
  "A0,-3,7,3,75,100;A0,-3,7,3,0,25;R-7,-3,3,4,0;R4,-3,3,4,0;R-10,0,20,13,3",     // lock
  "C0,0,11;D6,-5,9",                                                             // moon
  "T-14,0,0,-13,14,0;R-9,-1,18,13,1;B-3,4,6,8,1",                                // home
  "R-14,-11,28,19,6;T-8,6,-8,14,0,6",                                            // chat
  "R-15,-8,30,16,8;B-10,-1,8,2,0;B-7,-4,2,8,0;D6,-2,2;D10,2,2",                  // game controller
  "T0,1,0,-12,3,-3;T0,1,3,-3,12,-3;T0,1,12,-3,5,3;T0,1,5,3,8,12;T0,1,8,12,0,6;"
  "T0,1,0,6,-8,12;T0,1,-8,12,-5,3;T0,1,-5,3,-12,-3;T0,1,-12,-3,-3,-3;T0,1,-3,-3,0,-12",   // star
  "C-5,-3,6;C5,-3,6;T-11,0,11,0,0,11",                                           // heart
  "T3,-14,-8,2,1,2;T-1,-2,8,-2,-3,14",                                           // lightning
  "R-10,-11,20,4,1;R-2,-11,4,23,1",                                              // text
  "R-13,-11,9,3,0;R-13,-11,3,9,0;R4,-11,9,3,0;R10,-11,3,9,0;"
  "R-13,8,9,3,0;R-13,2,3,9,0;R4,8,9,3,0;R10,2,3,9,0",                            // screenshot
  "R-12,-2,15,4,1;T2,-9,2,9,12,0",                                               // arrow right
  "R-3,-2,15,4,1;T-2,-9,-2,9,-12,0",                                             // arrow left
  "A0,2,11,3,10,90;R-2,-13,4,13,2",                                              // power
  "R-14,-10,12,6,2;R-14,-6,28,18,2",                                             // folder
  "C-5,8,5;R-1,-13,3,21,0;T2,-13,11,-8,2,-3",                                    // music note
  "C0,-3,9;R-9,-3,18,10,0;R-12,6,24,3,1;C0,11,3",                                // bell
  "R-14,-7,28,14,7;D0,0,6;C0,0,3",                                               // eye
  "A0,0,11,2,0,100;R-11,-1,22,2,0;R-1,-11,2,22,0",                               // web
  "R-12,-2,24,4,1;R-2,-12,4,24,1",                                               // plus
  "R-12,-2,24,4,1",                                                              // minus
  "L-11,0,-4,8,4;L-4,8,11,-9,4",                                                 // check
  "L-10,-10,10,10,4;L-10,10,10,-10,4",                                           // cross
  "A0,0,10,3,15,95;T-3,-15,-3,-5,5,-10",                                         // refresh
  "R-9,-11,6,22,1;R3,-11,6,22,1",                                                // pause
  "R-10,-10,20,20,2",                                                            // stop
  "T-8,-12,-8,12,11,0",                                                          // play
  "L-12,-7,-4,-7,3;L-4,-7,5,7,3;L5,7,9,7,3;T9,3,9,11,14,7;L-12,7,-4,7,3;L-4,7,5,-7,3;L5,-7,9,-7,3;T9,-11,9,-3,14,-7", // shuffle
  "R-12,-8,24,16,6;B-9,-5,18,10,3;B-2,-9,6,5,0;T0,-13,0,-3,7,-8",                // repeat
  "R-7,-13,14,26,3;B-5,-10,10,17,1;C0,10,1",                                     // phone
  "R-13,-9,26,18,2;B-11,-7,22,14,1;L-11,-7,0,2,2;L11,-7,0,2,2",                  // mail
  "R-12,-10,24,22,2;B-10,-4,20,14,1;R-7,-13,3,6,1;R4,-13,3,6,1;R-7,0,4,3,0;R-1,0,4,3,0;R5,0,4,3,0;R-7,5,4,3,0", // calendar
  "L-14,-10,-9,-10,2;L-9,-10,-6,5,2;R-8,-6,20,10,1;C-4,10,2;C8,10,2",            // cart
  "R-9,-12,18,12,4;A-9,-6,5,2,50,100;A9,-6,5,2,0,50;R-2,0,4,6,0;R-7,6,14,3,1;R-9,10,18,3,1", // trophy
  "C0,5,8;T-8,4,0,-13,8,4;T2,-2,8,-9,8,3",                                       // fire
  "C0,-3,11;R-7,4,14,9,3;D-4,-3,3;D4,-3,3;B-1,7,2,4,0",                          // skull
  "T-13,8,-13,-8,-5,0;T-5,0,0,-11,5,0;T5,0,13,-8,13,8;R-13,0,26,9,1",            // crown
  "C0,-3,10;R-10,-3,20,13,0;T-10,10,-4,10,-7,14;T-3,10,3,10,0,14;T4,10,10,10,7,14;D-4,-3,2;D4,-3,2", // ghost
  "R-11,-13,3,26,1;T-8,-12,12,-6,-8,0",                                          // flag
  "C0,-5,8;T-7,-1,7,-1,0,13;D0,-5,3",                                            // pin
  "C-5,2,7;C4,-2,8;R-12,2,24,8,4",                                               // cloud
  "C0,0,6;L0,-13,0,-9,2;L0,9,0,13,2;L-13,0,-9,0,2;L9,0,13,0,2;L-9,-9,-6,-6,2;L6,6,9,9,2;L-9,9,-6,6,2;L6,-6,9,-9,2", // sun
  "A-3,-3,9,3,0,100;L3,3,12,12,4",                                               // search
  "R-2,-13,4,6,1;R-2,7,4,6,1;R-13,-2,6,4,1;R7,-2,6,4,1;L-9,-9,-6,-6,4;L6,6,9,9,4;L-9,9,-6,6,4;L6,-6,9,-9,4;C0,0,9;D0,0,4", // settings
  "A0,8,16,3,87,100;A0,8,16,3,0,13;A0,8,10,3,85,100;A0,8,10,3,0,15;C0,8,3",      // wi-fi
  "L-6,-6,6,6,2;L6,6,0,12,2;L0,12,0,-12,2;L0,-12,6,-6,2;L6,-6,-6,6,2",           // bluetooth
  "C0,-6,6;R-6,-6,12,14,2;T-6,2,-11,10,-6,8;T6,2,11,10,6,8;T-3,8,3,8,0,14;D0,-4,2", // rocket
  "R-12,-2,6,13,1;R-5,-2,16,13,3;T-5,-2,2,-13,4,-2",                             // thumbs up
  "R-14,-8,28,16,2;B-12,-6,24,12,1;R-10,-4,3,3,0;R-5,-4,3,3,0;R0,-4,3,3,0;R5,-4,3,3,0;R-6,2,12,3,0", // keyboard
  "R-7,-12,14,24,7;B-1,-10,2,6,1",                                               // mouse
  "R-11,-4,16,14,3;A6,3,5,2,0,50;R-12,12,18,2,1;L-6,-12,-6,-7,2;L-1,-12,-1,-7,2", // coffee
  "R-12,-4,24,16,1;R-13,-8,26,5,1;B-2,-8,4,20,0;C-4,-11,3;C4,-11,3",             // gift
  "A-5,0,7,3,0,100;A5,0,7,3,0,100",                                              // link
  "L-6,-8,-12,0,3;L-12,0,-6,8,3;L6,-8,12,0,3;L12,0,6,8,3;L3,-11,-3,11,2",        // code
  "C0,-6,6;R-11,3,22,10,5",                                                      // person
  "C-5,-5,5;C6,-4,4;R-13,2,16,9,4;R2,3,11,8,4",                                  // people
  "A0,0,12,3,0,100;R-1,-8,3,9,1;R-1,-1,8,3,1",                                   // clock
  "R-13,-10,26,20,2;B-11,-8,22,16,1;T-9,6,-2,-2,4,6;T0,6,5,0,10,6;C5,-4,2",      // picture
};
const char* const ICON_NAMES[NICONS] = {
  "None", "Play / pause", "Next", "Previous", "Volume up", "Volume down", "Mute", "Microphone", "Mic off",
  "Headphones", "Camera", "Record", "Screen", "Lock", "Moon", "Home", "Chat", "Controller", "Star", "Heart",
  "Lightning", "Text", "Screenshot", "Arrow right", "Arrow left", "Power", "Folder", "Music", "Bell", "Eye", "Web",
  "Plus", "Minus", "Check", "Cross", "Refresh", "Pause", "Stop", "Play", "Shuffle", "Repeat", "Phone", "Mail", "Calendar", "Cart", "Trophy", "Fire", "Skull", "Crown", "Ghost", "Flag", "Pin", "Cloud", "Sun", "Search", "Settings", "Wi-Fi", "Bluetooth", "Rocket", "Thumbs up", "Keyboard", "Mouse", "Coffee", "Gift", "Link", "Code", "Person", "People", "Clock", "Picture",
};

static void thick_line(int x0, int y0, int x1, int y1, float w, uint16_t c) {
  float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
  if (len < 0.5f) return;
  float nx = -dy / len * w / 2, ny = dx / len * w / 2;
  tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
  tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
static void draw_icon(int id, int cx, int cy, uint16_t col, uint16_t under) {
  if (id <= 0 || id >= NICONS) return;
  if (cy + 16 < strip_top() || cy - 16 >= strip_bottom()) return;
  const char* s = ICON_SHAPES[id];
  while (*s) {
    char op = *s++;
    int v[7] = { 0 }, n = 0;
    while (n < 7) {
      v[n++] = strtol(s, (char**)&s, 10);
      if (*s != ',') break;
      s++;
    }
    if (*s == ';') s++;
    switch (op) {
      case 'R': case 'B': rrect(cx + v[0], cy + v[1], v[2], v[3], v[4], op == 'R' ? col : under); break;
      case 'C': case 'D': dot(cx + v[0], cy + v[1], v[2], op == 'C' ? col : under); break;
      case 'A': ring(cx + v[0], cy + v[1], v[2], v[3], col, v[4] / 100.0f, v[5] / 100.0f); break;
      case 'T': tri(cx + v[0], cy + v[1], cx + v[2], cy + v[3], cx + v[4], cy + v[5], col); break;
      case 'L': thick_line(cx + v[0], cy + v[1], cx + v[2], cy + v[3], v[4], col); break;
    }
  }
}

// ---------------------------------------------------------------- saved buttons
static const char STARTER[] PROGMEM = R"JSON({"style":{"shape":0,"back":1,"labels":1},"pages":2,"keys":[
[{"l":"Play","a":"media:playpause","c":"#1db954","i":1},{"l":"Back","a":"media:prev","c":"#2b3440","i":3},
 {"l":"Skip","a":"media:next","c":"#2b3440","i":2},{"l":"Mute","a":"media:mute","c":"#c0392b","i":6},
 {"l":"Vol -","a":"media:voldown","c":"#2b3440","i":5},{"l":"Vol +","a":"media:volup","c":"#2b3440","i":4},
 {"l":"Mic","a":"keys:F13","c":"#5865f2","i":8},{"l":"Deafen","a":"keys:F14","c":"#5865f2","i":9},
 {"l":"Snip","a":"keys:WIN+SHIFT+S","c":"#e67e22","i":22},{"l":"Desktop","a":"keys:WIN+D","c":"#34495e","i":12},
 {"l":"Lock","a":"keys:WIN+L","c":"#34495e","i":13},{"l":"More","a":"page:next","c":"#4b5563","i":23}],
[{"l":"Scene 1","a":"keys:F15","c":"#8e44ad","i":12},{"l":"Scene 2","a":"keys:F16","c":"#8e44ad","i":12},
 {"l":"Scene 3","a":"keys:F17","c":"#8e44ad","i":12},{"l":"Record","a":"keys:F18","c":"#c0392b","i":11},
 {"l":"Stream","a":"keys:F19","c":"#e74c3c","i":10},{"l":"Clip","a":"keys:F20","c":"#16a085","i":20},
 {"l":"BRB","a":"keys:F21","c":"#2c3e50","i":16},{"l":"Starting","a":"keys:F22","c":"#2c3e50","i":18},
 {"l":"143X","a":"open:https://dsc.gg/143x","c":"#5865f2","i":17},{"l":"Mantle","a":"open:https://mantlesoftware.net","c":"#111827","i":65},
 {},{"l":"Back","a":"page:prev","c":"#4b5563","i":24}]]})JSON";

static uint16_t parse_colour(const char* s) {
  if (!s || s[0] != '#' || strlen(s) < 7) return RGB(43, 52, 64);
  long v = strtol(s + 1, nullptr, 16);
  return RGB(v >> 16, (v >> 8) & 255, v & 255);
}
static void key_from(JsonObject o, DeckKey& d, int p, int k) {
  strlcpy(d.label, o["l"] | "", sizeof(d.label));
  strlcpy(d.action, o["a"] | "", sizeof(d.action));
  d.color = parse_colour(o["c"] | "#2b3440");
  d.icon = min<int>(o["i"] | 0, NICONS - 1);
  char path[32]; deck_pic_path(path, p, k);
  d.pic = (o["p"] | 0) && media().exists(path);
}
static void style_from(JsonDocument& doc) {
  JsonObject st = doc["style"];
  style.shape = min<int>(st["shape"] | 0, 5);
  style.back = min<int>(st["back"] | 1, 2);
  style.labels = st["labels"] | 1;
  style.mac = (st["os"] | 0) == 1;
  keys_mac = style.mac;
  npages = constrain((int)(doc["pages"] | 1), 1, DECK_PAGES);
}
static void page_path(char* out, int p) { sprintf(out, "/dp%d.json", p); }

// a whole layout in one go: the starter buttons, and layouts saved by older versions
bool deck_save_all(const String& json) {
  JsonDocument doc;
  if (json.length() > 8000 || deserializeJson(doc, json) || doc["keys"].isNull()) return false;
  JsonArray pages = doc["keys"];
  for (int p = 0; p < DECK_PAGES; p++) {
    char path[16]; page_path(path, p);
    if (p < (int)pages.size()) { File f = LittleFS.open(path, "w"); if (f) { serializeJson(pages[p], f); f.close(); } }
    else LittleFS.remove(path);
  }
  doc.remove("keys");
  if (doc["pages"].isNull()) doc["pages"] = pages.size();
  File f = LittleFS.open("/deck.json", "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  deck_changed = true;
  return true;
}

static void deck_load(int want) {
  static bool again;                                              // only ever retry once (storage trouble)
  {
    JsonDocument doc;
    File f = LittleFS.open("/deck.json", "r");
    bool ok = f && !deserializeJson(doc, f);
    if (f) f.close();
    if (ok && !doc["keys"].isNull()) {                            // saved by an older version: split it up
      String old; serializeJson(doc, old); doc.clear();
      if (!again) { again = true; deck_save_all(old); deck_changed = false; deck_load(want); again = false; return; }
    }
    if (!ok && !again) { again = true; deck_save_all(String(FPSTR(STARTER))); deck_changed = false; deck_load(want); again = false; return; }
    style_from(doc);
  }
  if (want < 0 || want >= npages) want = 0;
  page = want;
  memset(keys, 0, sizeof(keys));
  JsonDocument doc;
  char path[16]; page_path(path, page);
  File f = LittleFS.open(path, "r");
  if (f && !deserializeJson(doc, f)) {
    JsonArray ks = doc.as<JsonArray>();
    for (int k = 0; k < DECK_KEYS && k < (int)ks.size(); k++) key_from(ks[k], keys[k], page, k);
  }
  if (f) f.close();
  dirty = true;
}
static void go_page(int p) { if (p != page || deck_changed) deck_load(p); }

String deck_style_json() {
  File f = LittleFS.open("/deck.json", "r");
  if (!f) return "{}";
  String s = f.readString();
  f.close();
  return s;
}
String deck_page_json(int p) {
  char path[16]; page_path(path, p);
  File f = LittleFS.open(path, "r");
  if (!f) return "[]";
  String s = f.readString();
  f.close();
  return s;
}
bool deck_save_style(const String& json) {
  JsonDocument doc;
  if (json.length() > 600 || deserializeJson(doc, json) || doc["style"].isNull()) return false;
  File f = LittleFS.open("/deck.json", "w");
  if (!f) return false;
  f.print(json);
  f.close();
  int n = constrain((int)(doc["pages"] | 1), 1, DECK_PAGES);
  for (int p = n; p < DECK_PAGES; p++) { char path[16]; page_path(path, p); LittleFS.remove(path); }   // pages taken away
  deck_changed = true;
  return true;
}
bool deck_save_page(int p, const String& json) {
  JsonDocument doc;
  if (p < 0 || p >= DECK_PAGES || json.length() > 3000 || deserializeJson(doc, json) || !doc.is<JsonArray>()) return false;
  char path[16]; page_path(path, p);
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  f.print(json);
  f.close();
  deck_changed = true;
  return true;
}
void deck_pic_path(char* out, int p, int k) { char n[16]; sprintf(n, "/k%d_%d.raw", p, k); media_path(out, 32, n); }

void deck_begin() {
  deck_load(0);
  keys_begin();
}

// ---------------------------------------------------------------- drawing
static int key_x(int k) { return 6 + (k % 4) * (KEY_W + 4); }
static int key_y(int k) { return 24 + (k / 4) * (KEY_H + 4); }
static int key_at(int x, int y) {
  for (int k = 0; k < DECK_KEYS; k++)
    if (x >= key_x(k) - 2 && x < key_x(k) + KEY_W + 2 && y >= key_y(k) - 2 && y < key_y(k) + KEY_H + 2) return k;
  return -1;
}
static bool light(uint16_t c) {                                   // light colour: dark writing on it
  int r = (c >> 11) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
  return r * 299 + g * 587 + b * 114 > 165000;
}

// a button's own picture, read from storage a few rows at a time
static uint16_t* picrows;                 // only while the buttons are being drawn
static void draw_picture(int p, int k, int x, int y, int r) {
  int y0 = max(y, strip_top()), y1 = min(y + KEY_H, strip_bottom());
  if (y0 >= y1 || !picrows) return;
  char path[32]; deck_pic_path(path, p, k);
  File f = media().open(path, "r");
  if (!f) return;
  f.seek((y0 - y) * KEY_W * 2);
  f.read((uint8_t*)picrows, (y1 - y0) * KEY_W * 2);
  f.close();
  image_part(x, y, KEY_W, KEY_H, picrows, y0 - y, y1 - y0, r);
}

static void draw_key(int k) {
  const DeckKey& d = keys[k];
  int x = key_x(k), y = key_y(k);
  if (y + KEY_H < strip_top() || y >= strip_bottom()) return;
  bool down = k == pressed || (k == flashed && millis() < flash_until);
  bool empty = !d.label[0] && !d.action[0] && !d.icon && !d.pic;
  if (empty) { rrect(x, y, KEY_W, KEY_H, style.shape == 1 ? 3 : 12, WHITE, 10); return; }
  if (down) { x += 3; y += 3; }
  int w = down ? KEY_W - 6 : KEY_W, h = down ? KEY_H - 6 : KEY_H;
  uint16_t c = down ? mix(d.color, WHITE, 90) : d.color;
  uint16_t ink = light(c) ? RGB(16, 18, 22) : WHITE, under = c;
  int r = style.shape == 1 ? 3 : style.shape == 2 ? min(w, h) / 2 : 12;
  int cx = x + w / 2, cy = y + h / 2;

  if (d.pic) {
    draw_picture(page, k, key_x(k), key_y(k), r);
    if (down) shade(x - 3, y - 3, KEY_W, KEY_H, WHITE, 70);
    if (style.labels && d.label[0]) {
      shade(key_x(k), key_y(k) + KEY_H - 18, KEY_W, 18, 0, 140);
      text_center(cx, key_y(k) + KEY_H - 18, d.label, F_SMALL, WHITE);
    }
    return;
  }
  switch (style.shape) {
    case 2: dot(cx, cy, r, c); break;                                         // circle
    case 3: rrect(x, y, w, h, r, c); rrect(x + 2, y + 2, w - 4, h - 4, r - 2, mix(c, 0, 215));   // outline
            under = mix(c, 0, 215); ink = mix(c, WHITE, 110); break;
    case 4: rrect(x, y, w, h, r, c, 120); rrect(x + 1, y + 1, w - 2, h / 2, r - 1, WHITE, 28);    // glass
            under = c; ink = WHITE; break;
    case 5: rrect(x, y, w, h, r, mix(c, WHITE, 140)); rrect(x + 1, y + 1, w - 2, h - 2, r - 1, c);   // neon: lit tube edge
            under = mix(c, 0, 190); rrect(x + 3, y + 3, w - 6, h - 6, r - 3, under);
            shade(x + 3, y + 3, w - 6, 2, c, 120); ink = mix(c, WHITE, 150); break;
    default: rrect(x, y, w, h, r, c);
  }
  bool lab = style.labels && d.label[0];
  int iy = lab ? cy - 8 : cy;
  if (d.icon) draw_icon(d.icon, cx, iy, ink, under);
  if (lab) {
    int ty = d.icon ? cy + 12 : cy - F_SMALL.height / 2;
    if (text_width(d.label, F_SMALL) <= w - 6) text_center(cx, ty, d.label, F_SMALL, ink);
    else text(x + 3, ty, d.label, F_SMALL, ink, x + 3, x + w - 3);
  }
}

static void deck_scene() {
  if (style.back == 0) fill(0, 0, SCR_W, LCD_H, RGB(6, 7, 9));
  else {
    uint16_t t = style.back == 2 ? accent() : theme().accent;
    vgradient(0, 0, SCR_W, LCD_H, mix(theme().top, t, 30), theme().bottom);
    glow(30, 0, 150, t, 36);
  }
  // top bar: pages, clock, Bluetooth
  int gap = npages > 6 ? 9 : 12;
  for (int p = 0; p < npages && npages > 1; p++) dot(12 + p * gap, 11, p == page ? 3 : 2, p == page ? WHITE : FAINT);
  char c[12]; clock_text(c);
  text(npages > 1 ? 14 + npages * gap : 8, 3, c, F_SMALL, DIM);
  const char* bt = keys_connected() ? "Connected" : "Pair: " KEYS_NAME;
  uint16_t btc = keys_connected() ? C_GAME : FAINT;
  int tw = text_width(bt, F_SMALL);
  text(SCR_W - 8 - tw, 3, bt, F_SMALL, btc);
  dot(SCR_W - 14 - tw, 11, 3, btc);
  for (int k = 0; k < DECK_KEYS; k++) draw_key(k);
  draw_toast();
}

// ---------------------------------------------------------------- touch
enum { TE_NONE, TE_DOWN, TE_TAP, TE_HOLD, TE_SWIPE_L, TE_SWIPE_R, TE_CANCEL };
static bool t_down, t_long;
static int t_x0, t_y0, t_x, t_y, t_up;
static uint32_t t_at, t_poll;
static int touch_event() {
  uint32_t now = millis();
  if (now - t_poll < 12) return TE_NONE;
  t_poll = now;
  int x, y;
  if (touch_read(x, y)) {
    t_up = 0;
    t_x = x; t_y = y;
    if (!t_down) { t_down = true; t_long = false; t_x0 = x; t_y0 = y; t_at = now; return TE_DOWN; }
    if (!t_long && now - t_at > 800) {
      t_long = true;
      if (abs(t_x - t_x0) < 30 && abs(t_y - t_y0) < 30) return TE_HOLD;
    }
    if (abs(t_x - t_x0) > 30) return TE_CANCEL;                   // sliding, not pressing
    return TE_NONE;
  }
  if (t_down && ++t_up >= 2) {                                    // two "not touching" readings in a row: let go
    t_down = false;
    int dx = t_x - t_x0, dy = t_y - t_y0;
    if (abs(dx) > 60 && abs(dx) > 2 * abs(dy)) return dx < 0 ? TE_SWIPE_L : TE_SWIPE_R;
    if (t_long) return TE_NONE;
    return TE_TAP;
  }
  return TE_NONE;
}

static void run(int k) {
  const char* a = keys[k].action;
  if (!a[0]) return;
  if (!strncmp(a, "page:", 5)) {
    const char* v = a + 5;
    if (!strcmp(v, "next")) go_page((page + 1) % npages);
    else if (!strcmp(v, "prev")) go_page((page + npages - 1) % npages);
    else { int n = atoi(v) - 1; if (n >= 0 && n < npages) go_page(n); }
    return;
  }
  if (!keys_connected()) { ui_info("NOT PAIRED YET", "On your computer, open Bluetooth", "and add \"" KEYS_NAME "\""); return; }
  keys_send(a);
}

bool deck_press(int p, int k) {
  if (p < 0 || p >= DECK_PAGES || k < 0 || k >= DECK_KEYS) return false;
  go_page(p);
  if (!showing) showing = true;
  flashed = k; flash_until = millis() + 200; last_touch = millis();
  run(k);
  dirty = true;
  return true;
}

bool buttons_on() { return has_touch() && cfg.mode == MODE_NONE; }
bool deck_showing() { return showing; }
void deck_hide() { showing = false; pressed = -1; }

bool deck_step(int& press) {
  press = 0;
  if (deck_changed) { deck_changed = false; deck_load(page); }
  uint32_t now = millis();
  int ev = touch_event();
  if (!showing) {
    if (ev == TE_TAP && !buttons_on()) press = 1;                 // no buttons: the screen is the BOOT button
    else if (ev == TE_TAP) { showing = true; dirty = true; last_touch = now; }   // first tap only wakes it
    else if (ev == TE_HOLD) press = 2;
    if (!showing) return false;
  } else {
    if (ev != TE_NONE) last_touch = now;
    switch (ev) {
      case TE_DOWN: pressed = t_y0 >= 20 ? key_at(t_x0, t_y0) : -1; if (pressed >= 0) dirty = true; break;
      case TE_CANCEL: if (pressed >= 0) { pressed = -1; dirty = true; } break;
      case TE_TAP:
        if (t_y0 < 20 && npages > 1) go_page((page + (t_x0 < SCR_W / 2 ? npages - 1 : 1)) % npages);   // top bar: left / right half
        else if (pressed >= 0) { flashed = pressed; flash_until = now + 160; run(pressed); }
        pressed = -1; dirty = true; break;
      case TE_SWIPE_L: go_page((page + 1) % npages); pressed = -1; dirty = true; break;
      case TE_SWIPE_R: go_page((page + npages - 1) % npages); pressed = -1; dirty = true; break;
      case TE_HOLD: pressed = -1; dirty = true; break;
    }
    if (cfg.deck_back && !t_down && now - last_touch > cfg.deck_back * 1000UL) { deck_hide(); return false; }
  }
  bool flashing = flashed >= 0 && now < flash_until + 40;
  if (dirty || flashing || toast_showing() || now - last_draw > 1000) {
    dirty = false;
    last_draw = now;
    if (flashed >= 0 && now >= flash_until + 40) flashed = -1;
    bool any_pic = false;
    for (auto& k : keys) any_pic |= k.pic;
    if (any_pic) picrows = (uint16_t*)malloc(KEY_W * STRIP_H * 2);
    lcd_frame_full(deck_scene);
    free(picrows); picrows = nullptr;
  }
  return true;
}
