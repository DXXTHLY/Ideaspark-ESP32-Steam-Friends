// settings.h - everything the setup page can change, saved in the ESP32's
// flash so nothing personal ever has to be typed into the code.
#pragma once
#include <Arduino.h>

// The players the Server Edition follows until you change them: "Nickname username" per line
#define SRV_DEFAULT_PLAYERS "DrDonut DrDonutt\nWizox W1zoX_\nFarex Farex_x\nJettism Jettism\nDXXTHLY contactx\nQndres Qndres\nohnePixel EricLamont\nSteak Steakwad\nDream Dream"

enum Mode : uint8_t { MODE_STEAM, MODE_SPOTIFY, MODE_NONE, MODE_SERVER };   // MODE_NONE: just the buttons (2.8" touch screen)
                                                                          // MODE_SERVER: game-server stats (Server Edition)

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
  // Screen
  uint8_t lcd_type;            // LCD_AUTO, LCD_19 or LCD_28 (see display.h)
  uint8_t lcd_fix;             // 2.8" colour fix: 1 = invert, 2 = swap red/blue, 3 = both
  bool    tc_ok;               // touch has been calibrated
  int16_t tc[4];               // raw touch readings at x=20, x=300, y=20, y=220
  bool    tc_swap, tc_flip;    // the touch chip's X/Y are swapped; screen was flipped when calibrating
  // Buttons (2.8" touch screen)
  uint8_t deck_back;           // seconds without a touch before the buttons hide, 0 = never
  bool    deck_bt;             // act as a Bluetooth keyboard
  // Game-server stats (Server Edition)
  uint8_t srv;                 // which server, see SERVERS in gameserver.cpp
  String  srv_key;             // that server's API key
  String  srv_players;         // one player per line: "Nickname username" or just "username"
  uint8_t srv_secs;            // seconds per player card
  uint8_t srv_rank;            // which stat the leaderboard ranks by
  uint16_t srv_rate;           // lookups an hour the key allows (the donutstats.org plan)
  bool    srv_al_on, srv_al_off, srv_al_kill;   // pop-ups: came online, went offline, got kills
};
extern Settings cfg;
extern uint8_t running_mode;   // the mode running right now (cfg.mode can change before the restart)

void cfg_load();
void cfg_save();
bool cfg_ready();              // enough is filled in to start (Wi-Fi + what the chosen mode needs)
void cfg_save_login();
void cfg_save_touch();         // the touch calibration         // just the Spotify login (it changes now and then)
void cfg_reset();
