// upgrade.h - AUDISTAT installing its own updates, so the board never has to come
// out of its case (no BOOT button).
//
// Needs a board installed with room for a second copy of AUDISTAT
// (Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA)"). On boards installed with
// "Huge APP" (like the 1.9" one) this is simply switched off and USB works as always.
//
// Three ways in, all taking the AUDISTAT.ino.bin from Sketch > Export Compiled Binary
// (or the update file from the AUDISTAT website):
//   Wi-Fi     the Updates box on the settings page
//   SD card   copy it to the card as AUDISTAT.ino.bin or audistat-update.bin, restart
//   USB       the update page on the AUDISTAT website talks to AUDISTAT over the cable
#pragma once
#include <Arduino.h>

bool upd_possible();                     // this board can update itself
void upd_from_sd();                      // at start-up: install an update file from the card
void upd_serial_loop();                  // call often: listens for an update over USB
// Wi-Fi uploads (the settings page)
bool upd_begin(size_t size, size_t guess = 0);   // size 0: not known yet (guess is for the progress bar)
bool upd_write(const uint8_t* data, size_t n);
bool upd_end();
void upd_abort();
const char* upd_error();
void upd_set_how(const char* how);      // what the update screen says ("over Wi-Fi")
