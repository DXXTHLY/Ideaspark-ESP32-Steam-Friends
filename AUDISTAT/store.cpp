// store.cpp - see store.h
#include "store.h"
#include "display.h"
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>

static bool sd_ok;

void store_begin() {
  if (!has_touch()) return;                                     // the 1.9" board has no card slot
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);
  sd_ok = SD.begin(PIN_SD_CS, SPI, 10000000, "/sd", 2, false);  // shares the screen's wires, 10 MHz is plenty
  if (sd_ok && SD.cardType() == CARD_NONE) { SD.end(); sd_ok = false; }
  if (sd_ok && !SD.exists("/audistat")) SD.mkdir("/audistat");
  if (sd_ok) Serial.printf("[store] SD card: %u MB free\n", (unsigned)((SD.totalBytes() - SD.usedBytes()) >> 20));
  else Serial.println("[store] no SD card, using the board's own storage");
}
bool store_sd() { return sd_ok; }
fs::FS& media() { return sd_ok ? (fs::FS&)SD : (fs::FS&)LittleFS; }
uint64_t media_free() { return sd_ok ? SD.totalBytes() - SD.usedBytes() : LittleFS.totalBytes() - LittleFS.usedBytes(); }
uint64_t media_total() { return sd_ok ? SD.totalBytes() : LittleFS.totalBytes(); }
void media_path(char* out, size_t n, const char* name) { snprintf(out, n, "%s%s", sd_ok ? "/audistat" : "", name); }
