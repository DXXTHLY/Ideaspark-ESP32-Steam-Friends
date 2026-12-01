// keys.cpp - Bluetooth keyboard and media keys (NimBLE-Arduino library).
#include "keys.h"
#include "settings.h"
#include "deck.h"
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

static NimBLEServer* server;
static NimBLECharacteristic *kb_in, *media_in;
static bool started;
bool keys_mac;

// What the board tells the computer it is: a keyboard (report 1) plus media keys (report 2)
static const uint8_t REPORT_MAP[] = {
  0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x01,
  0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,   // Ctrl, Shift, Alt, Win
  0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
  0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05, 0x91, 0x02,                           // keyboard lights
  0x95, 0x01, 0x75, 0x03, 0x91, 0x01,
  0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x73, 0x05, 0x07, 0x19, 0x00, 0x29, 0x73, 0x81, 0x00,   // up to 6 keys
  0xC0,
  0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02,
  0x15, 0x00, 0x26, 0xFF, 0x03, 0x19, 0x00, 0x2A, 0xFF, 0x03, 0x75, 0x10, 0x95, 0x01, 0x81, 0x00,   // one media key
  0xC0,
};

void keys_begin() {
  if (started || !buttons_on()) return;
  NimBLEDevice::init(KEYS_NAME);
  NimBLEDevice::setSecurityAuth(true, false, true);              // remember the computer, no PIN
  server = NimBLEDevice::createServer();
  server->advertiseOnDisconnect(true);
  NimBLEHIDDevice* hid = new NimBLEHIDDevice(server);
  kb_in = hid->getInputReport(1);
  hid->getOutputReport(1);                                        // caps lock light etc. (ignored)
  media_in = hid->getInputReport(2);
  hid->setManufacturer("DXXTHLY");
  hid->setPnp(0x02, 0x303A, 0x8D01, 0x0100);
  hid->setHidInfo(0x00, 0x02);
  hid->setReportMap((uint8_t*)REPORT_MAP, sizeof(REPORT_MAP));
  hid->setBatteryLevel(100);
  server->start();
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->setAppearance(0x03C1);                                     // shows up with a keyboard icon
  adv->addServiceUUID(hid->getHidService()->getUUID());
  adv->setName(KEYS_NAME);
  adv->start();
  started = true;
}
bool keys_on() { return started; }
bool keys_connected() { return started && server->getConnectedCount() > 0; }
void keys_forget() { if (started) NimBLEDevice::deleteAllBonds(); }

// ---------------------------------------------------------------- sending
static void send_kb(uint8_t mods, const uint8_t* k, int n) {
  uint8_t r[8] = { mods, 0 };
  for (int i = 0; i < n && i < 6; i++) r[2 + i] = k[i];
  kb_in->setValue(r, sizeof(r));
  kb_in->notify();
  delay(12);
}
static void tap(uint8_t mods, const uint8_t* k, int n) {
  send_kb(mods, k, n);
  send_kb(0, nullptr, 0);                                         // let go
}
static void media(uint16_t usage) {
  uint8_t r[2] = { (uint8_t)usage, (uint8_t)(usage >> 8) };
  media_in->setValue(r, 2); media_in->notify(); delay(12);
  r[0] = r[1] = 0;
  media_in->setValue(r, 2); media_in->notify(); delay(12);
}

// ---------------------------------------------------------------- key names
struct Named { const char* name; uint8_t code; };
static const Named NAMES[] = {
  { "ENTER", 0x28 }, { "RETURN", 0x28 }, { "ESC", 0x29 }, { "ESCAPE", 0x29 }, { "BACKSPACE", 0x2A }, { "TAB", 0x2B },
  { "SPACE", 0x2C }, { "CAPSLOCK", 0x39 }, { "PRTSC", 0x46 }, { "PRINTSCREEN", 0x46 }, { "SCROLLLOCK", 0x47 },
  { "PAUSE", 0x48 }, { "INSERT", 0x49 }, { "HOME", 0x4A }, { "PGUP", 0x4B }, { "PAGEUP", 0x4B }, { "DELETE", 0x4C },
  { "DEL", 0x4C }, { "END", 0x4D }, { "PGDN", 0x4E }, { "PAGEDOWN", 0x4E }, { "RIGHT", 0x4F }, { "LEFT", 0x50 },
  { "DOWN", 0x51 }, { "UP", 0x52 }, { "MENU", 0x65 },
};
// a typed character: key code, plus whether Shift is needed (US keyboard layout)
static bool char_key(char c, uint8_t& code, bool& shift) {
  static const char PLAIN[] = "-=[]\\#;'`,./";
  static const char SHIFTED[] = "_+{}|~:\"~<>?";
  static const uint8_t CODES[] = { 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };
  shift = false;
  if (c >= 'a' && c <= 'z') { code = 0x04 + c - 'a'; return true; }
  if (c >= 'A' && c <= 'Z') { code = 0x04 + c - 'A'; shift = true; return true; }
  if (c >= '1' && c <= '9') { code = 0x1E + c - '1'; return true; }
  if (c == '0') { code = 0x27; return true; }
  if (c == ' ') { code = 0x2C; return true; }
  if (c == '\n') { code = 0x28; return true; }
  const char* top = "!@#$%^&*()";                                 // Shift + 1..0
  if (const char* p = strchr(top, c)) { code = 0x1E + (p - top); shift = true; return true; }
  for (int i = 0; i < 12; i++) {
    if (c == PLAIN[i] && c != '#') { code = CODES[i]; return true; }
    if (c == SHIFTED[i] && i != 5) { code = CODES[i]; shift = true; return true; }
  }
  return false;
}
static bool key_code(const char* name, uint8_t& code, uint8_t& mods) {
  if (name[0] && !name[1]) {                                      // one character (letters: no Shift unless asked)
    bool shift; if (!char_key(isalpha(name[0]) ? tolower(name[0]) : name[0], code, shift)) return false;
    if (shift) mods |= 0x02;
    return true;
  }
  if ((name[0] == 'F' || name[0] == 'f') && isdigit(name[1])) {   // F1..F24
    int n = atoi(name + 1);
    if (n >= 1 && n <= 12) { code = 0x3A + n - 1; return true; }
    if (n >= 13 && n <= 24) { code = 0x68 + n - 13; return true; }
    return false;
  }
  for (auto& k : NAMES) if (!strcasecmp(name, k.name)) { code = k.code; return true; }
  return false;
}

static bool send_combo(const char* s) {
  uint8_t mods = 0, k[6]; int n = 0;
  char part[16];
  while (*s) {
    int len = 0;
    while (*s && *s != '+' && len < 15) part[len++] = *s++;
    part[len] = 0;
    if (*s == '+') s++;
    if (!len && *s == 0 && s[-1] == '+') strcpy(part, "+");      // "CTRL++" means the + key
    if (!strcasecmp(part, "CTRL") || !strcasecmp(part, "CONTROL")) mods |= 0x01;
    else if (!strcasecmp(part, "SHIFT")) mods |= 0x02;
    else if (!strcasecmp(part, "ALT") || !strcasecmp(part, "OPTION")) mods |= 0x04;
    else if (!strcasecmp(part, "WIN") || !strcasecmp(part, "CMD") || !strcasecmp(part, "GUI") || !strcasecmp(part, "META")) mods |= 0x08;
    else if (part[0] && n < 6) { uint8_t c; if (key_code(part, c, mods)) k[n++] = c; }
  }
  if (!n && !mods) return false;
  tap(mods, k, n);
  return true;
}
static void type_text(const char* s) {
  while (*s) {
    if (!strncasecmp(s, "{enter}", 7)) { uint8_t c = 0x28; tap(0, &c, 1); s += 7; continue; }
    if (!strncasecmp(s, "{tab}", 5)) { uint8_t c = 0x2B; tap(0, &c, 1); s += 5; continue; }
    uint8_t code; bool shift;
    if ((uint8_t)*s < 0x80 && char_key(*s, code, shift)) tap(shift ? 0x02 : 0, &code, 1);
    s++;
  }
}

bool keys_send(const char* a) {
  if (!keys_connected()) return false;
  if (!strncmp(a, "media:", 6)) {
    struct { const char* n; uint16_t u; } M[] = { { "playpause", 0xCD }, { "next", 0xB5 }, { "prev", 0xB6 }, { "stop", 0xB7 },
                                                  { "mute", 0xE2 }, { "volup", 0xE9 }, { "voldown", 0xEA } };
    for (auto& m : M) if (!strcmp(a + 6, m.n)) { media(m.u); return true; }
    return false;
  }
  if (!strncmp(a, "keys:", 5)) return send_combo(a + 5);
  if (!strncmp(a, "text:", 5)) { type_text(a + 5); return true; }
  if (!strncmp(a, "open:", 5) && a[5]) {
    uint8_t c = keys_mac ? 0x2C : 0x15;                             // Cmd+Space (Spotlight) or Win+R (Run box)
    tap(0x08, &c, 1);
    delay(500);                                                     // give the box a moment to appear
    type_text(a + 5);
    delay(keys_mac ? 400 : 60);
    c = 0x28;
    tap(0, &c, 1);                                                  // Enter
    return true;
  }
  return false;
}
