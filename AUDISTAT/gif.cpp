// gif.cpp - see gif.h. Uses AnimatedGIF by Larry Bank (in src/); frames go straight to
// the screen line by line, centred (bigger GIFs are cropped to the middle).
#include "gif.h"
#include "display.h"
#include <LittleFS.h>
#include "store.h"

#include "src/AnimatedGIF/AnimatedGIF.h"   // included with AUDISTAT: nothing extra to install

static AnimatedGIF* gif;                 // only exists while the screensaver runs (about 24 KB)
static int off_x, off_y;                 // where the GIF's top-left corner lands on screen
static uint16_t line[SCR_W];

static void* g_open(const char* name, int32_t* size) {
  File* f = new File(media().open(name, "r"));
  if (!*f) { delete f; return nullptr; }
  *size = f->size();
  return f;
}
static void g_close(void* h) { File* f = (File*)h; f->close(); delete f; }
static int32_t g_read(GIFFILE* gf, uint8_t* buf, int32_t len) {
  File* f = (File*)gf->fHandle;
  if (gf->iPos + len > gf->iSize) len = gf->iSize - gf->iPos;
  if (len <= 0) return 0;
  int32_t n = f->read(buf, len);
  gf->iPos = f->position();
  return n;
}
static int32_t g_seek(GIFFILE* gf, int32_t pos) {
  File* f = (File*)gf->fHandle;
  f->seek(pos);
  gf->iPos = f->position();
  return gf->iPos;
}

int gif_height() { return has_touch() ? LCD_H : SCR_H; }
static void g_draw(GIFDRAW* d) {
  int y = off_y + d->iY + d->y;
  if (y < 0 || y >= gif_height()) return;
  int x0 = off_x + d->iX;
  const uint8_t* src = d->pPixels;
  int w = d->iWidth;
  if (x0 < 0) { src -= x0; w += x0; x0 = 0; }             // cropped on the left
  if (x0 + w > SCR_W) w = SCR_W - x0;                      // ...and on the right
  if (w <= 0) return;
  if (!d->ucHasTransparency) {
    for (int i = 0; i < w; i++) line[i] = d->pPalette[src[i]];
    lcd_rows_full(x0, y, w, 1, line);
    return;
  }
  // with see-through pixels, send only the solid runs so the previous frame shows through
  int i = 0;
  while (i < w) {
    while (i < w && src[i] == d->ucTransparent) i++;
    int start = i, n = 0;
    while (i < w && src[i] != d->ucTransparent) line[n++] = d->pPalette[src[i++]];
    if (n) lcd_rows_full(x0 + start, y, n, 1, line);
  }
}

const char* gif_path() { static char p[32]; media_path(p, sizeof(p), GIF_PATH); return p; }
bool gif_available() { return media().exists(gif_path()); }

bool gif_start() {
  if (gif) return true;
  if (!gif_available()) return false;
  gif = new AnimatedGIF;
  if (!gif) return false;
  gif->begin(LITTLE_ENDIAN_PIXELS);
  if (!gif->open(gif_path(), g_open, g_close, g_read, g_seek, g_draw)) { delete gif; gif = nullptr; return false; }
  off_x = (SCR_W - gif->getCanvasWidth()) / 2;
  off_y = (gif_height() - gif->getCanvasHeight()) / 2;
  lcd_clear(0);
  return true;
}

int gif_frame() {
  if (!gif) return 100;
  int wait = 0;
  if (!gif->playFrame(false, &wait)) gif->reset();          // the end: start over (no flash: frame 1 covers it)
  return max(wait, 20);
}

void gif_stop() {
  if (!gif) return;
  gif->close();
  delete gif;
  gif = nullptr;
}

