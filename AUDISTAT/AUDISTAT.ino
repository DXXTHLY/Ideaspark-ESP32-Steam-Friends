/*
 *  AUDISTAT  v1.5.0  -  by DXXTHLY
 *  ------------------------------
 *  A little desk screen. Works on two kinds of hardware, and finds out which on its own:
 *
 *    ESP32 board with a built-in 1.9" 170x320 screen (ideaspark and similar)
 *    any ESP32 (ESP-WROOM-32 dev board) wired to a 2.8" 240x320 touch screen
 *      (ILI9341 + XPT2046, sold as TPM408-2.8, MSP2807 and similar) - see WIRING.md
 *
 *  Pick what it shows on its settings page:
 *
 *    Steam Friends   who's online and what they're playing, with pop-ups
 *    Spotify         what you're listening to, with album art and colours,
 *                    a clock when nothing plays, and screensavers (even your own GIF)
 *
 *  The 2.8" touch screen also gets buttons (like a Stream Deck): tap the screen
 *  and your buttons show up. They work as a Bluetooth keyboard - media keys,
 *  shortcuts, F13-F24 for Discord / OBS, typed text - set up on the settings page.
 *
 *  No settings in the code: the first time it starts, the board makes its own
 *  Wi-Fi hotspot called "AUDISTAT-Setup". Join it with your phone (or scan the
 *  QR code on the screen) and fill in the page that opens. Later, change
 *  anything at http://audistat.local from any phone or computer on your Wi-Fi.
 *  Nothing is logged or sent anywhere except to Steam or Spotify themselves.
 *
 *  2.8" touch:   tap        show your buttons (they hide again on their own)
 *                hold 1 s   same as holding BOOT
 *                finger on the screen while starting: redo the touch setup
 *
 *  BOOT button:  tap        next page / next friend   (Spotify: show the last song)
 *                hold 1 s   list <-> spotlight        (Spotify: screensaver preview)
 *                hold 5 s   back to setup
 *
 *  Board:      ESP32 Dev Module  (Tools > Board > esp32 > ESP32 Dev Module)
 *  Partition:  Tools > Partition Scheme > "Huge APP (3MB No OTA/1MB SPIFFS)"
 *  Upload:     Tools > Upload Speed > 115200
 *  Libraries:  ArduinoJson (Benoit Blanchon), TJpg_Decoder (Bodmer), NimBLE-Arduino (h2zero, version 2.x)
 *              - all from Tools > Manage Libraries
 *              (the GIF player, AnimatedGIF by Larry Bank, is included in src/AnimatedGIF)
 *
 *  Files:
 *    display.*    screen driver, drawing and text     fonts.h     the Inter typeface
 *    net.*        secure web requests                 settings.*  saved settings
 *    steam.*      Steam friends and pictures          spotify.*   Spotify now playing and login
 *    ui.*         shared screens and the button       ui_steam.cpp / ui_music.cpp  each mode's screens
 *    portal.*     the settings page and setup hotspot gif.*       GIF screensaver
 *    qr.*         QR codes                            deck.*      the button screen (2.8")
 *    keys.*       Bluetooth keyboard (2.8")
 */
#include <WiFi.h>
#include <LittleFS.h>
#include "display.h"
#include "settings.h"
#include "net.h"
#define AUDISTAT_VERSION "1.5.0"
extern const char* const AUDISTAT_VER = AUDISTAT_VERSION;
#include "store.h"
#include "upgrade.h"
#include <esp_bt.h>
#include "steam.h"
#include "spotify.h"
#include "portal.h"
#include "ui.h"
#include "deck.h"
#include "gameserver.h"
#include "edition.h"
#include "keys.h"

static void memory_note(const char* when) {
  Serial.printf("[memory] %s: %uK free, biggest piece %uK\n", when, (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
}

void setup() {
  Serial.setRxBufferSize(4096);       // room for updates arriving over USB
  Serial.begin(115200);
  delay(400);
  Serial.printf("\n[start] AUDISTAT %s%s\n", AUDISTAT_VERSION, AUDISTAT_SERVER_EDITION ? " Server Edition" : "");
  cfg_load();
  Serial.println("[start] settings loaded");
  lcd_begin();
  Serial.println("[start] screen ready");
  // Memory is set aside for Bluetooth at power-on. Only the 2.8" board's buttons use it,
  // so everywhere else (and with Bluetooth keys off) it's handed back for Steam and Spotify.
  if (!buttons_on()) esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
  memory_note("screen ready");
  if (!LittleFS.begin(false)) {      // stores pictures (background, album art, GIF, buttons)
    Serial.println("[start] preparing storage (first start only, can take a minute)");
    LittleFS.format();
    LittleFS.begin(false);
  }
  Serial.printf("[start] storage ready: %u KB free of %u KB\n",
                (unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024), (unsigned)(LittleFS.totalBytes() / 1024));
  store_begin();                     // SD card (2.8" board)
  memory_note("storage ready");
  upd_from_sd();                     // an update file waiting on the card? install it
  if (has_touch()) keys_begin();     // Bluetooth first, while memory is still in one piece
  memory_note("Bluetooth ready");
  net_begin();
  ui_begin();
  Serial.println("[start] showing the intro");
  ui_splash();
  ui_touch_setup();
  Serial.println("[start] intro done");

  if (want_setup()) {
    portal_setup_mode();
    ui_setup_screen();               // runs until the settings are saved, then restarts
  }

  // only the chosen mode runs, so it has all the memory to itself
  running_mode = cfg.mode;
  if (running_mode == MODE_NONE && !has_touch()) running_mode = MODE_SPOTIFY;   // buttons need the touch screen
  if (running_mode == MODE_SERVER && !AUDISTAT_SERVER_EDITION) running_mode = MODE_STEAM;   // only in the Server Edition
  if (running_mode == MODE_SPOTIFY) spotify_start();
  else if (running_mode == MODE_STEAM) steam_start();
  else if (running_mode == MODE_SERVER) server_start();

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
  if (has_touch()) deck_begin();                 // the buttons and Bluetooth, after Wi-Fi has settled
  memory_note("Wi-Fi up");
  if (online) {
    String ip = "or http://" + WiFi.localIP().toString();
    ui_info("SETTINGS PAGE", "http://" HOST_NAME ".local", ip.c_str());
  }
}

void loop() {
  portal_loop();
  upd_serial_loop();                 // an update coming in over USB?
  ui_loop();
}
