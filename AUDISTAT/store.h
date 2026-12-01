// store.h - where pictures and GIFs are kept.
//
// The 2.8" touch board can have a micro SD card in the screen's SD slot. When a
// card is in, button pictures and the screensaver GIF live on it (in /audistat),
// so there's room for lots. Without one, they go in the board's own storage.
// Settings, button layouts and album art always stay in the board's own storage.
#pragma once
#include <Arduino.h>
#include <FS.h>

#define PIN_SD_CS 5                      // screen's SD_CS pin (SD_SCK, SD_MOSI, SD_MISO share 18, 23, 19)

void     store_begin();                  // looks for a card (2.8" board only)
bool     store_sd();                     // a card is in use
fs::FS&  media();                        // where pictures and GIFs go
uint64_t media_free();
uint64_t media_total();
void     media_path(char* out, size_t n, const char* name);   // "/k0_1.raw" -> "/audistat/k0_1.raw" on a card
