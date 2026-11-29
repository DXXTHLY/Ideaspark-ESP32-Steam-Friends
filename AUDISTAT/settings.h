// settings.h - everything the setup page can change, saved in the ESP32's
// flash so nothing personal ever has to be typed into the code.
#pragma once
#include <Arduino.h>

enum Mode : uint8_t { MODE_STEAM, MODE_SPOTIFY };

struct Settings {
  uint8_t mode;                // what the display shows: Steam friends or Spotify
  String  ssid, pass;          // Wi-Fi
  String  key;                 // Steam Web API key
  String  profile;             // what the user typed: ID, profile link or custom name
  String  steamid;             // the 17-digit ID it resolves to
  String  tz;                  // POSIX time zone rule
  uint8_t theme;               // background theme, see THEMES in ui.cpp
  uint8_t bright;              // 10..255
  bool    night;               // dim at night
  uint8_t night_from, night_to;
  bool    al_online, al_play, al_stop, al_offline;   // which pop-ups to show
  bool    show_recent;         // "recently online" page
  bool    h24;                 // 24-hour clock
  bool    flip;                // screen upside down
  uint8_t page_secs;           // seconds per page
  uint8_t bg_dim;              // how much to darken a custom background, 0..220
  // Spotify
  String  sp_client;           // the Client ID of the user's own Spotify app
  String  sp_refresh;          // login that lasts (refresh token); never shown on the page
  String  sp_verifier;         // one-time secret for the login in progress
  bool    sp_colors;           // tint the screen with the album's colours
  uint8_t ss_after;            // minutes of nothing playing before the screensaver, 0 = never
  uint8_t ss_type;             // which screensaver, see SAVERS in music.cpp
};
extern Settings cfg;
extern uint8_t running_mode;   // the mode running right now (cfg.mode can change before the restart)

void cfg_load();
void cfg_save();
bool cfg_ready();              // enough is filled in to start (Wi-Fi + what the chosen mode needs)
void cfg_save_login();         // just the Spotify login (it changes now and then)
void cfg_reset();
