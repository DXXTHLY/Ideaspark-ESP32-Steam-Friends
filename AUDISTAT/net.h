// net.h - secure web requests that work on every ESP32 core version.
//
// Some board packages only get through with one way of connecting, so each
// request tries up to three ways and remembers the one that worked. Replies are
// read straight into the JSON parser, a little at a time, because this board
// doesn't have memory to spare for whole replies.
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#define NET_BAD_REPLY -100            // the server answered, but the reply couldn't be read

struct NetRequest {
  const char* what;                   // shown on the settings page while it runs, e.g. "Friend list"
  String      url;                    // https://...
  String      auth;                   // optional "Authorization" header value
  String      form;                   // optional: sends a POST with this form body
};

// Sends the request and parses a JSON reply (keeping only what the filter asks for).
// Returns the HTTP code, NET_BAD_REPLY, or below 0 when it couldn't connect.
int net_json(const NetRequest& req, JsonDocument& doc, JsonDocument& filter);

// Downloads a small file. sink() gets the data in pieces; return false from it to stop.
// Returns the number of bytes, or below 0 on failure (minus the HTTP code if the server said no).
typedef bool (*NetSink)(void* ctx, const uint8_t* data, size_t n);
int net_download(const char* url, int max_bytes, NetSink sink, void* ctx);

// What's happening, for the settings page and the screen
extern char              net_stage[64];     // e.g. "Friend list: way 2, try 1 of 4"
extern volatile uint32_t net_stage_at;      // millis() when that started
extern char              net_diag[64];      // result of the connection check after a failure
extern volatile int      net_last_code;     // last answer: HTTP code, or below 0
void net_set_stage(const char* fmt, ...);

// The JPEG decoder is shared by everything that shows pictures
void jpeg_lock();
void jpeg_unlock();
void net_begin();                           // call once at start-up
