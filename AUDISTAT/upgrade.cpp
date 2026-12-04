// upgrade.cpp - see upgrade.h
#include "upgrade.h"
#include "store.h"
#include "display.h"
#include "ui_kit.h"
#include "edition.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include <SD.h>

static size_t total, done;
static int shown = -1;
static char err[64];
static const char* how = "";

bool upd_possible() { return esp_ota_get_next_update_partition(nullptr) != nullptr; }

// ---------------------------------------------------------------- the screen while it updates
static void scene_update() {
  fill(0, 0, SCR_W, LCD_H, RGB(10, 12, 16));
  int y = LCD_H / 2 - 40;
  text_center(160, y, "Updating", F_TITLE, WHITE);
  text_center(160, y + 30, how, F_SMALL, DIM);
  rrect(60, y + 56, 200, 10, 5, RGB(40, 46, 56));
  int pct = total ? min<int>(100, done * 100 / total) : 0;
  if (pct) rrect(60, y + 56, max(10, 2 * pct), 10, 5, C_GAME);
  char p[24]; snprintf(p, sizeof(p), "%d%%  -  don't unplug", pct);
  text_center(160, y + 74, p, F_SMALL, FAINT);
}
static void progress(bool force = false) {
  int pct = total ? min<int>(100, done * 100 / total) : 0;
  if (!force && pct / 4 == shown / 4) return;                   // redraw every 4%
  shown = pct;
  lcd_brightness(cfg.bright);
  lcd_frame_full(scene_update);
}

bool upd_begin(size_t size, size_t guess) {
  err[0] = 0; done = 0; total = size ? size : guess; shown = -1;
  if (!upd_possible()) { strcpy(err, "This board was installed without room to update itself."); return false; }
  if (!Update.begin(size ? size : UPDATE_SIZE_UNKNOWN)) { snprintf(err, sizeof(err), "Couldn't start: %s", Update.errorString()); return false; }
  progress(true);
  return true;
}
bool upd_write(const uint8_t* data, size_t n) {
  if (Update.write((uint8_t*)data, n) != n) { snprintf(err, sizeof(err), "Write failed: %s", Update.errorString()); Update.abort(); return false; }
  done += n;
  progress();
  return true;
}
bool upd_end() {
  if (!Update.end(true)) { snprintf(err, sizeof(err), "Not a working AUDISTAT file: %s", Update.errorString()); return false; }
  done = total ? total : done;
  progress(true);
  return true;
}
void upd_abort() { Update.abort(); }
const char* upd_error() { return err; }
void upd_set_how(const char* h) { how = h; }

// ---------------------------------------------------------------- SD card
void upd_from_sd() {
  if (!store_sd() || !upd_possible()) return;
  const char* NAMES[] = { "/AUDISTAT.ino.bin", "/audistat-update.bin" };
  for (const char* name : NAMES) {
    File f = SD.open(name, "r");
    if (!f) continue;
    how = "from the SD card";
    Serial.printf("[update] installing %s from the SD card\n", name);
    bool ok = upd_begin(f.size());
    static uint8_t buf[2048];
    while (ok && f.available()) {
      size_t n = f.read(buf, sizeof(buf));
      ok = upd_write(buf, n);
    }
    f.close();
    ok = ok && upd_end();
    String done_name = String(name) + (ok ? ".installed" : ".failed");   // so it isn't installed again on every start
    SD.remove(done_name.c_str());
    SD.rename(name, done_name.c_str());
    if (ok) { delay(800); ESP.restart(); }
    Serial.printf("[update] failed: %s\n", err);
    return;
  }
}

// ---------------------------------------------------------------- USB
// The AUDISTAT website sends:  "AUDISTAT?"           we answer "@AUDISTAT <version> <0/1> <main/server>"
//                              "UPDATE <bytes>"      we answer "@READY" or "@ERR ..."
//                              then 1024-byte blocks, each answered "@K" (the last one may be shorter)
// and at the end we answer "@DONE" and restart. Answers start with @ so log lines can't be mistaken for them.
extern const char* const AUDISTAT_VER;
static char line[40];
static uint8_t llen;
static void receive(size_t size) {
  how = "over USB";
  if (!upd_begin(size)) { Serial.printf("\n@ERR %s\n", err); return; }
  Serial.print("\n@READY\n");
  static uint8_t block[1024];
  size_t left = size;
  while (left) {
    size_t want = min(left, sizeof(block)), got = 0;
    uint32_t t = millis();
    while (got < want) {
      int a = Serial.available();
      if (a > 0) { got += Serial.readBytes(block + got, min((size_t)a, want - got)); t = millis(); }
      else if (millis() - t > 6000) { upd_abort(); Serial.print("\n@ERR the cable went quiet\n"); return; }
      else delay(1);
    }
    if (!upd_write(block, got)) { Serial.printf("\n@ERR %s\n", err); return; }
    left -= got;
    Serial.print("\n@K\n");
  }
  if (!upd_end()) { Serial.printf("\n@ERR %s\n", err); return; }
  Serial.print("\n@DONE\n");
  Serial.flush();
  delay(800);
  ESP.restart();
}
void upd_serial_loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (llen < sizeof(line) - 1) line[llen++] = c; continue; }
    line[llen] = 0; llen = 0;
    if (!strcmp(line, "AUDISTAT?")) Serial.printf("\n@AUDISTAT %s %d %s\n", AUDISTAT_VER, upd_possible() ? 1 : 0, AUDISTAT_SERVER_EDITION ? "server" : "main");
    else if (!strncmp(line, "UPDATE ", 7)) receive(strtoul(line + 7, nullptr, 10));
  }
}
