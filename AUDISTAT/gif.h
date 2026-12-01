// gif.h - plays the user's GIF screensaver (/saver.gif on the display's storage).
#pragma once
#include <Arduino.h>

#define GIF_PATH "/saver.gif"
#define GIF_MAX_BYTES 700000          // biggest GIF taken in the board's own storage (less if it's fuller)
#define GIF_MAX_SD    4000000         // ...and on an SD card
int gif_height();                      // 170, or 240 on the 2.8" screen (the GIF gets the whole screen)
const char* gif_path();                // where the GIF is kept (on the SD card if there is one)

bool gif_available();                 // a GIF has been uploaded (and can be played)
bool gif_start();                     // open it and clear the screen (false if it can't be played)
int  gif_frame();                     // draw the next frame; returns how long to show it (ms)
void gif_stop();                      // close it and give the memory back
