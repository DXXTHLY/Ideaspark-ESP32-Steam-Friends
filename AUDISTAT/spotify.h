// spotify.h - what's playing on the user's Spotify, fetched in the background.
//
// Login uses Spotify's "PKCE" method: the user creates their own free Spotify
// app, pastes its Client ID into the settings page and logs in once. No client
// secret is needed and nothing goes through anyone else's server.
#pragma once
#include <Arduino.h>

#define SP_REDIRECT "http://127.0.0.1:8888/callback"   // must be added to the user's Spotify app exactly like this
#define ART 112                                        // album art size on screen

enum SpotifyStatus : uint8_t {
  SP_NEED_LOGIN,     // no login yet (or it was removed)
  SP_LOGGING_IN,     // finishing a login from the settings page
  SP_LOADING,        // logged in, first answer not here yet
  SP_OK,
  SP_NO_WIFI,
  SP_NET_ERROR,      // can't reach Spotify
  SP_DENIED,         // Spotify said no (403): usually no Premium, or not on the app's user list
};

struct NowPlaying {
  bool     active;                   // something is loaded (playing or paused)
  bool     playing;
  bool     episode;                  // a podcast episode rather than a song
  char     id[40];
  char     title[100];
  char     artist[100];              // or the show, for podcasts
  char     album[100];
  char     device[40];               // "Kitchen speaker"
  uint32_t duration_ms, progress_ms;
  uint32_t rx_at;                    // millis() when progress_ms was true
};

extern NowPlaying np;                // read under sp_lock()
extern volatile uint8_t sp_status;
extern uint16_t sp_accent;           // a colour taken from the album art
extern volatile bool sp_have_accent;
extern uint16_t today_tracks;        // listening stats for today
extern uint32_t today_ms;
extern char sp_login_msg[96];
extern volatile uint32_t sp_last_ok;  // millis() of the last good answer from Spotify
extern uint32_t sp_poll_ms;           // how long that answer took        // result of the last login attempt, for the settings page

void spotify_start();                // launch the background task
void sp_lock();
void sp_unlock();
const uint16_t* sp_art();            // ART x ART pixels, or nullptr while there's no picture
uint32_t sp_progress();              // current position in ms, moving smoothly between updates
String sp_login_url();               // starts a login: the address to open in the browser
void sp_submit(const String& pasted);   // the address (or code) the browser ended up on after logging in
void sp_logout();
