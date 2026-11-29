/*
 *  AUDISTAT  v1.3.1  -  by DXXTHLY
 *  ------------------------------
 *  A little desk screen for an ESP32 board with a built-in 1.9" 170x320 screen.
 *  Pick what it shows on its settings page:
 *
 *    Steam Friends   who's online and what they're playing, with pop-ups
 *    Spotify         what you're listening to, with album art and colours,
 *                    a clock when nothing plays, and screensavers (even your own GIF)
 *
 *  No settings in the code: the first time it starts, the board makes its own
 *  Wi-Fi hotspot called "AUDISTAT-Setup". Join it with your phone (or scan the
 *  QR code on the screen) and fill in the page that opens. Later, change
 *  anything at http://audistat.local from any phone or computer on your Wi-Fi.
 *  Nothing is logged or sent anywhere except to Steam or Spotify themselves.
 *
 *  BOOT button:  tap        next page / next friend   (Spotify: show the last song)
 *                hold 1 s   list <-> spotlight        (Spotify: screensaver preview)
 *                hold 5 s   back to setup
 *
 *  Board:      ESP32 Dev Module  (Tools > Board > esp32 > ESP32 Dev Module)
 *  Partition:  Tools > Partition Scheme > "Huge APP (3MB No OTA/1MB SPIFFS)"
 *  Upload:     Tools > Upload Speed > 115200
 *  Libraries:  ArduinoJson (Benoit Blanchon), TJpg_Decoder (Bodmer) - from Tools > Manage Libraries
 *              (the GIF player, AnimatedGIF by Larry Bank, is included in src/AnimatedGIF)
 *
 *  Files:
 *    display.*    screen driver, drawing and text     fonts.h     the Inter typeface
 *    net.*        secure web requests                 settings.*  saved settings
 *    steam.*      Steam friends and pictures          spotify.*   Spotify now playing and login
 *    ui.*         shared screens and the button       ui_steam.cpp / ui_music.cpp  each mode's screens
 *    portal.*     the settings page and setup hotspot gif.*       GIF screensaver
 *    qr.*         QR codes
 */
#include <WiFi.h>
#include <LittleFS.h>
#include "display.h"
#include "settings.h"
#include "net.h"
#include "steam.h"
#include "spotify.h"
#include "portal.h"
#include "ui.h"

void setup() {
  Serial.begin(115200);
  cfg_load();
  lcd_begin();
  LittleFS.begin(true);              // stores pictures (background, album art, GIF)
  net_begin();
  ui_begin();
  ui_splash();

  if (want_setup()) {
    portal_setup_mode();
    ui_setup_screen();               // runs until the settings are saved, then restarts
  }

  // only the chosen mode runs, so it has all the memory to itself
  running_mode = cfg.mode;
  if (running_mode == MODE_SPOTIFY) spotify_start(); else steam_start();

  WiFi.persistent(false);                        // Wi-Fi details live in our own settings
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                          // keeps the settings page quick to answer
  WiFi.setTxPower(WIFI_POWER_19_5dBm);           // full Wi-Fi power: this board's antenna needs it for steady connections
  WiFi.setHostname(HOST_NAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  bool online = ui_connect();
  configTzTime(cfg.tz.c_str(), "pool.ntp.org", "time.google.com");
  portal_home_mode();
  if (online) {
    String ip = "or http://" + WiFi.localIP().toString();
    ui_info("SETTINGS PAGE", "http://" HOST_NAME ".local", ip.c_str());
  }
}

void loop() {
  portal_loop();
  ui_loop();
}
