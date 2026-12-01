// deck.h - the button screen on the 2.8" touch board (think Stream Deck).
//
// Tap the screen and your buttons show up; leave it alone and it slides back to
// Spotify, Steam or the screensaver. Buttons are set up on the settings page.
// Saved as /deck.json (style and page count), one /dp<page>.json per page, and
// optional pictures in /k<page>_<button>.raw. Only the page on screen is in memory.
#pragma once
#include <Arduino.h>

#define DECK_PAGES 10
#define DECK_KEYS  12                    // 4 across, 3 down
#define KEY_W      74                    // button size on screen (and of button pictures)
#define KEY_H      68
#define NICONS     70                    // built-in icons, 0 = none

struct DeckKey {
  char     label[20];
  char     action[80];                   // see keys.h
  uint16_t color;
  uint8_t  icon;
  bool     pic;                          // has its own picture
};
struct DeckStyle {
  uint8_t shape;                         // 0 rounded, 1 square, 2 circle, 3 outline, 4 glass, 5 neon
  uint8_t back;                          // 0 black, 1 theme colours, 2 album / theme accent
  bool    labels;
  bool    mac;                           // the computer is a Mac
};

extern const char* const ICON_SHAPES[NICONS];   // how each icon is drawn (also sent to the settings page)
extern const char* const ICON_NAMES[NICONS];
extern volatile bool deck_changed;       // the settings page saved new buttons

void deck_begin();                       // load the buttons, start Bluetooth
bool buttons_on();                       // the buttons (and Bluetooth) run: 2.8" board with "Buttons" picked
bool deck_showing();
// Call every loop on the 2.8" board. Handles touch and draws the buttons when they're up.
// Returns true while the buttons are showing. press is set to what the touch did while
// the buttons are hidden: 1 = a tap (only when the buttons are off), 2 = a hold. These
// work like tapping and holding BOOT.
bool deck_step(int& press);
void deck_hide();
bool deck_press(int page, int key);      // "try it" from the settings page
String deck_style_json();                // the saved style and page count, for the settings page
String deck_page_json(int page);         // one page of buttons, as a JSON list
bool deck_save_style(const String& json);
bool deck_save_page(int page, const String& json);
bool deck_save_all(const String& json);  // a whole layout at once (small ones only)
void deck_pic_path(char* out, int page, int key);
