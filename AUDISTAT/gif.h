// gif.h - plays the user's GIF screensaver (/saver.gif on the display's storage).
#pragma once
#include <Arduino.h>

#define GIF_PATH "/saver.gif"
#define GIF_MAX_BYTES 700000          // the storage has room for about this much

bool gif_available();                 // a GIF has been uploaded (and can be played)
bool gif_start();                     // open it and clear the screen (false if it can't be played)
int  gif_frame();                     // draw the next frame; returns how long to show it (ms)
void gif_stop();                      // close it and give the memory back
