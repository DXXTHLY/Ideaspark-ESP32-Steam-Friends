// settings.cpp - settings stored with the ESP32 Preferences library.
#include "settings.h"
#include <Preferences.h>

Settings cfg;
uint8_t running_mode;
static Preferences prefs;

void cfg_load() {
  prefs.begin("audistat", true);
  cfg.mode        = prefs.getUChar("mode", MODE_STEAM);
  cfg.ssid        = prefs.getString("ssid", "");
  cfg.pass        = prefs.getString("pass", "");
  cfg.key         = prefs.getString("key", "");
  cfg.profile     = prefs.getString("profile", "");
  cfg.steamid     = prefs.getString("steamid", "");
  cfg.tz          = prefs.getString("tz", "EST5EDT,M3.2.0,M11.1.0");
  cfg.theme       = prefs.getUChar("theme", 0);
  cfg.bright      = prefs.getUChar("bright", 220);
  cfg.night       = prefs.getBool("night", true);
  cfg.night_from  = prefs.getUChar("nfrom", 22);
  cfg.night_to    = prefs.getUChar("nto", 7);
  cfg.al_online   = prefs.getBool("aon", true);
  cfg.al_play     = prefs.getBool("aplay", true);
  cfg.al_stop     = prefs.getBool("astop", true);
  cfg.al_offline  = prefs.getBool("aoff", false);
  cfg.show_recent = prefs.getBool("recent", true);
  cfg.h24         = prefs.getBool("h24", false);
  cfg.flip        = prefs.getBool("flip", false);
  cfg.page_secs   = prefs.getUChar("page", 8);
  cfg.bg_dim      = prefs.getUChar("bgdim", 120);
  cfg.sp_client   = prefs.getString("spid", "");
  cfg.sp_refresh  = prefs.getString("sprt", "");
  cfg.sp_verifier = prefs.getString("spver", "");
  cfg.sp_colors   = prefs.getBool("spcol", true);
  cfg.ss_after    = prefs.getUChar("ssafter", 5);
  cfg.ss_type     = prefs.getUChar("sstype", 0);
  cfg.lcd_type    = prefs.getUChar("lcd", 0);
  cfg.lcd_fix     = prefs.getUChar("lcdfix", 0);
  cfg.tc_ok       = prefs.getBool("tcok3", false);
  prefs.getBytes("tc", cfg.tc, sizeof(cfg.tc));
  cfg.tc_swap     = prefs.getBool("tcswap", false);
  cfg.tc_flip     = prefs.getBool("tcflip", false);
  cfg.deck_back   = prefs.getUChar("dback", 10);
  cfg.deck_bt     = prefs.getBool("dbt", true);
  cfg.srv         = prefs.getUChar("srv", 0);
  cfg.srv_key     = prefs.getString("srvkey", "");
  cfg.srv_players = prefs.getString("srvpl", SRV_DEFAULT_PLAYERS);
  cfg.srv_secs    = prefs.getUChar("srvsecs", 8);
  cfg.srv_rank    = prefs.getUChar("srvrank", 0);
  cfg.srv_rate    = prefs.getUShort("srvrate", 60);
  cfg.srv_al_on   = prefs.getBool("srvaon", true);
  cfg.srv_al_off  = prefs.getBool("srvaoff", false);
  cfg.srv_al_kill = prefs.getBool("srvakill", true);
  prefs.end();
}

void cfg_save() {
  prefs.begin("audistat", false);
  prefs.putUChar("mode", cfg.mode);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("pass", cfg.pass);
  prefs.putString("key", cfg.key);
  prefs.putString("profile", cfg.profile);
  prefs.putString("steamid", cfg.steamid);
  prefs.putString("tz", cfg.tz);
  prefs.putUChar("theme", cfg.theme);
  prefs.putUChar("bright", cfg.bright);
  prefs.putBool("night", cfg.night);
  prefs.putUChar("nfrom", cfg.night_from);
  prefs.putUChar("nto", cfg.night_to);
  prefs.putBool("aon", cfg.al_online);
  prefs.putBool("aplay", cfg.al_play);
  prefs.putBool("astop", cfg.al_stop);
  prefs.putBool("aoff", cfg.al_offline);
  prefs.putBool("recent", cfg.show_recent);
  prefs.putBool("h24", cfg.h24);
  prefs.putBool("flip", cfg.flip);
  prefs.putUChar("page", cfg.page_secs);
  prefs.putUChar("bgdim", cfg.bg_dim);
  prefs.putString("spid", cfg.sp_client);
  prefs.putBool("spcol", cfg.sp_colors);
  prefs.putUChar("ssafter", cfg.ss_after);
  prefs.putUChar("sstype", cfg.ss_type);
  prefs.putUChar("lcd", cfg.lcd_type);
  prefs.putUChar("lcdfix", cfg.lcd_fix);
  prefs.putUChar("dback", cfg.deck_back);
  prefs.putBool("dbt", cfg.deck_bt);
  prefs.putUChar("srv", cfg.srv);
  prefs.putString("srvkey", cfg.srv_key);
  prefs.putString("srvpl", cfg.srv_players);
  prefs.putUChar("srvsecs", cfg.srv_secs);
  prefs.putUChar("srvrank", cfg.srv_rank);
  prefs.putUShort("srvrate", cfg.srv_rate);
  prefs.putBool("srvaon", cfg.srv_al_on);
  prefs.putBool("srvaoff", cfg.srv_al_off);
  prefs.putBool("srvakill", cfg.srv_al_kill);
  prefs.end();
  cfg_save_login();
}

void cfg_save_touch() {
  prefs.begin("audistat", false);
  prefs.putBool("tcok3", cfg.tc_ok);
  prefs.putBytes("tc", cfg.tc, sizeof(cfg.tc));
  prefs.putBool("tcswap", cfg.tc_swap);
  prefs.putBool("tcflip", cfg.tc_flip);
  prefs.end();
}

void cfg_save_login() {
  prefs.begin("audistat", false);
  if (prefs.getString("sprt", "") != cfg.sp_refresh) prefs.putString("sprt", cfg.sp_refresh);   // only write when it changed
  if (prefs.getString("spver", "") != cfg.sp_verifier) prefs.putString("spver", cfg.sp_verifier);
  prefs.end();
}

bool cfg_ready() {
  if (!cfg.ssid.length()) return false;
  if (cfg.mode == MODE_NONE || cfg.mode == MODE_SERVER) return true;   // the server key goes in afterwards, at audistat.local
  if (cfg.mode == MODE_SPOTIFY) return cfg.sp_client.length() > 0;   // the Spotify login itself happens later, at audistat.local
  return cfg.key.length() && cfg.profile.length();
}

void cfg_reset() {
  prefs.begin("audistat", false);
  prefs.clear();
  prefs.end();
  cfg_load();
}
