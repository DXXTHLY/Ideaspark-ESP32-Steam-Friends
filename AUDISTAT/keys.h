// keys.h - the 2.8" touch board pretends to be a Bluetooth keyboard, so its
// buttons can press keys on your computer. No program needed on the computer:
// pair "AUDISTAT Deck" once like a pair of headphones.
//
// What a button does is written as text, so it's easy to save and share:
//   media:playpause   media:next   media:prev   media:volup   media:voldown   media:mute   media:stop
//   keys:CTRL+SHIFT+M        any shortcut (CTRL, SHIFT, ALT, WIN plus up to 6 keys)
//   keys:F13                 F13-F24 are keys no keyboard has: free to bind in Discord, OBS, games
//   text:Hello there{enter}  types it out
//   open:https://youtube.com  open:spotify  open:steam://rungameid/730
//                            opens it like the Run box (Windows) or Spotlight (Mac) would:
//                            websites open in your default browser, whichever that is
//   page:2  page:next  page:prev   (handled by the button screen, not sent)
#pragma once
#include <Arduino.h>

#define KEYS_NAME "AUDISTAT Deck"

void keys_begin();                      // start Bluetooth (does nothing if it's switched off)
bool keys_on();                         // Bluetooth is running
bool keys_connected();                  // a computer is connected
bool keys_send(const char* action);     // false if it isn't a key action or nobody's connected
void keys_forget();                     // forget paired computers
extern bool keys_mac;                   // the computer is a Mac (changes how open: works)
