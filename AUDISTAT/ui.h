// ui.h - all the screens.
#pragma once
#include <Arduino.h>

#define PIN_BUTTON 0                 // the board's BOOT button

void ui_begin();                     // load the background, set brightness
void ui_splash();                    // animated title card (about 2 s)
bool want_setup();                   // no settings yet, BOOT held, or asked for from the menu
void ui_setup_screen();              // "set me up from your phone" - runs until restart
bool ui_connect();                   // Wi-Fi connecting animation, true when online
void ui_loop();                      // the main display, call from loop()
void ui_info(const char* title, const char* line1, const char* line2);  // pop-up message
