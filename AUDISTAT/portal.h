// portal.h - the settings web page, used from a phone or computer.
//
// First run: the board makes its own Wi-Fi hotspot and the page pops up when a
// phone joins it. After that: the same page is at http://audistat.local on
// your home network (or the IP address shown on the screen).
#pragma once
#include <Arduino.h>

#define SETUP_AP_NAME "AUDISTAT-Setup"
#define HOST_NAME     "audistat"

void portal_setup_mode();          // hotspot + captive page
void portal_home_mode();           // page on the home network
void portal_loop();                // call often

extern volatile bool settings_changed;    // display settings changed: re-apply
extern volatile bool background_changed;  // a new picture was uploaded or removed
extern volatile bool gif_changed;         // the screensaver GIF was replaced or removed
extern volatile uint32_t restart_at;      // millis() to restart at, 0 = never
