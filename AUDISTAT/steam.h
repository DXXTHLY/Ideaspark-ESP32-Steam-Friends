// steam.h - talks to the Steam Web API in the background (on the ESP32's
// second core) so the screen never freezes while data is loading.
#pragma once
#include <Arduino.h>

#define MAX_FRIENDS 250
#define AV_SIZE     32               // small avatars, as served by Steam
#define BIG_AV      64               // medium avatars, used in the spotlight view

enum Group : uint8_t { G_PLAYING, G_ONLINE, G_AWAY, G_OFFLINE };

struct Friend {
  uint64_t id;
  char     name[33];
  char     game[49];
  char     avhash[41];
  uint8_t  state;                   // Steam persona state 0..6
  uint8_t  group;                   // Group
  uint8_t  avfail;                  // failed picture downloads (gives up after 3)
  uint32_t lastoff;                 // unix time they last logged off
  uint32_t since;                   // unix time the current game/status began (0 = unknown)
  int8_t   slot;                    // avatar cache slot, -1 = not loaded
};

enum AlertKind : uint8_t { A_ONLINE, A_PLAYING, A_SWITCHED, A_STOPPED, A_OFFLINE };
struct Alert {
  uint8_t kind;
  char    name[33];
  char    sub[49];
  char    extra[24];                 // e.g. "played 1h 12m"
  int16_t idx;                       // friend index, for the avatar
};

enum SteamStatus : uint8_t { S_LOADING, S_OK, S_NO_WIFI, S_BAD_KEY, S_PRIVATE, S_BAD_ID, S_NET_ERROR };

extern Friend*  friends;            // all friends
extern uint16_t nfriends;
extern uint16_t order[MAX_FRIENDS]; // online friends, sorted: playing, online, away
extern uint16_t norder;
extern uint16_t recent[8];          // offline friends, most recently seen first
extern uint8_t  nrecent;
extern uint16_t counts[4];          // per Group
extern volatile uint8_t  steam_status;
extern volatile uint32_t last_update;   // unix time of the last good refresh
extern volatile bool     have_data;
extern char              pic_info[48];     // how the last profile picture went
int pictures_loaded();                     // pictures in memory right now
int pictures_known();                      // friends Steam gave a picture for

void steam_start();                 // launch the background task (call first)
void steam_lock();
void steam_unlock();
void steam_refresh_now();
bool steam_next_alert(Alert& a);
const uint16_t* avatar_of(const Friend& f);          // 32x32 or nullptr
void avatar_soon(const Friend& f);                  // this friend is on the next page: get the picture ready
void steam_want_big(int16_t idx);                    // ask for a 64x64 avatar
const uint16_t* big_avatar(int16_t idx);             // ready 64x64 or nullptr
uint32_t now_unix();                                 // 0 until the clock is set
const char* state_name(uint8_t state);
void format_duration(char* out, uint32_t seconds);   // "1h 12m"
void format_ago(char* out, uint32_t unix_then);      // "3h ago"
