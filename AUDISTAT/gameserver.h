// gameserver.h - stats for players on a game server (Server Edition).
//
// Each server is a small entry in SERVERS (gameserver.cpp): where its stats come from
// and which ones it has. Everything else - the player cards, leaderboard, heads,
// pop-ups, today's changes and the 7-day graph - is shared, so adding another
// server later only means adding another entry.
//
// Runs in the background on the ESP32's second core, like the Steam module.
#pragma once
#include <Arduino.h>
#include "steam.h"                       // Alert, now_unix(), format_duration(), format_ago()

#define SRV_MAX 16                       // players you can follow

enum SrvStat : uint8_t { ST_MONEY, ST_SHARDS, ST_KILLS, ST_DEATHS, ST_PLAYTIME, ST_MOBS, ST_PLACED, ST_BROKEN,
                         ST_SOLD, ST_SPENT, ST_COUNT };

struct SrvPlayer {
  char     nick[20];                     // what the screen calls them
  char     user[17];                     // their Minecraft username
  double   v[ST_COUNT];                  // stats right now
  bool     have;                         // stats have loaded
  bool     online;
  char     where[24];                    // where they are on the server, when online
  char     rank[20];
  uint32_t seen;                         // unix time they were last seen online (0 = not yet)
  double   day0[ST_COUNT];               // stats at the start of today (for "today")
  uint32_t day;                          // which day day0 belongs to (yyyymmdd)
  float    hist[7];                      // money at the end of each of the last 7 days, oldest first (0 = no data)
  uint16_t head[64];                     // their face, 8 x 8 (RGB565)
  bool     head_ok;
  uint8_t  head_fail;
  bool     missing;                      // the server doesn't know this username
  uint32_t upd;                          // unix time the server last updated their stats (0 = not told)
  uint32_t fetched;                      // millis() of our last look
};

struct GameServer {
  const char* name;                      // "DonutSMP", on the screen
  const char* label;                     // in the list on the settings page
  const char* key_help;                  // how to get an API key (HTML)
  uint16_t    stats;                     // which SrvStat it can have (bit per stat)
  bool        online;                    // it says who's online
  uint16_t    per_hour;                  // players it can look up an hour (0 = whatever plan is picked on the settings page)
  int (*fetch)(SrvPlayer& p, const String& key);   // fills v[], online, where, rank. Returns the HTTP code
};
extern const GameServer SERVERS[];
extern const int NSERVERS;

enum SrvStatus : uint8_t { V_LOADING, V_OK, V_NO_WIFI, V_NO_KEY, V_BAD_KEY, V_NO_PLAYERS, V_NET_ERROR, V_LIMIT };
extern SrvPlayer         splayers[SRV_MAX];
extern uint8_t           nsplayers;
extern volatile uint8_t  srv_status;
extern volatile uint32_t srv_updated;      // unix time of the last good answer
extern volatile uint16_t srv_got;          // stats the server has actually sent (bit per stat)

const GameServer& srv_def();                 // the server picked on the settings page
void server_start();
void server_lock();
void server_unlock();
bool server_next_alert(Alert& a);
void server_refresh_now();
bool srv_has(uint8_t stat);                  // ST_COUNT asks about K/D
uint32_t srv_cycle_secs();                   // about how often each player gets updated
const char* stat_label(uint8_t stat);        // "MONEY"
void stat_text(char* out, uint8_t stat, double v, bool sign = false);   // "$3.2M", "11.9K", "3d 10h"
double stat_today(const SrvPlayer& p, uint8_t stat);
double kd(const SrvPlayer& p);
void server_head(int x, int y, int size, int idx);   // draws their face (or a blank one while it loads)
