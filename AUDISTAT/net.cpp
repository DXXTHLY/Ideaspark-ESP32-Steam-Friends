// net.cpp - see net.h
#include "net.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <stdarg.h>
#include <strings.h>

char              net_stage[64];
volatile uint32_t net_stage_at;
char              net_diag[64];
volatile int      net_last_code;

static uint8_t method;                  // the way of connecting that worked last time (0, 1 or 2)
static char    reply_err[24];           // why a reply couldn't be read (NoMemory, IncompleteInput...)
static SemaphoreHandle_t jpeg_mutex;

void net_begin()   { jpeg_mutex = xSemaphoreCreateMutex(); }
void jpeg_lock()   { xSemaphoreTake(jpeg_mutex, portMAX_DELAY); }
void jpeg_unlock() { xSemaphoreGive(jpeg_mutex); }

void net_set_stage(const char* fmt, ...) {
  va_list a; va_start(a, fmt); vsnprintf(net_stage, sizeof(net_stage), fmt, a); va_end(a);
  net_stage_at = millis();
  Serial.printf("[net] %lus: %s\n", (unsigned long)(millis() / 1000), net_stage);
}

// ---------------------------------------------------------------- ways 1 and 2: HTTPClient
static void setup_client(WiFiClientSecure& c) {
  c.setInsecure();                      // fixed, well-known servers; replies hold nothing secret
  c.setHandshakeTimeout(12);            // seconds: give up on a stuck connection instead of waiting minutes
}

static int http_way(uint8_t how, const NetRequest& r, JsonDocument& doc, JsonDocument& filter) {
  HTTPClient http;
  http.setTimeout(15000);
  http.setReuse(false);
  http.useHTTP10(true);                 // plain replies, read straight into the parser
  WiFiClientSecure client;
  setup_client(client);
  bool ok = how == 0 ? http.begin(client, r.url) : http.begin(r.url);
  if (!ok) return -1;
  if (r.auth.length()) http.addHeader("Authorization", r.auth);
  int code;
  if (r.form.length()) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    code = http.POST(r.form);
  } else code = http.GET();
  if (code == 200 || (code >= 400 && code < 500)) {       // error replies can explain what went wrong
#ifdef ARDUINO
    static_cast<Stream&>(http.getStream()).setTimeout(8000);   // milliseconds to wait for slow data
#endif
    DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    if (e && code == 200) { snprintf(reply_err, sizeof(reply_err), "%s", e.c_str()); code = NET_BAD_REPLY; }
  }
  http.end();
  return code;
}

// ---------------------------------------------------------------- way 3: a hand-written request
// Reads a secure socket byte by byte, waiting a little for slow data. ArduinoJson reads from it directly.
struct SocketReader {
  WiFiClientSecure& c;
  int read() {
    uint32_t t = millis();
    while (!c.available()) {
      if (!c.connected() || millis() - t > 10000) return -1;
      delay(2);
    }
    return c.read();
  }
  size_t readBytes(char* buf, size_t n) {
    size_t i = 0;
    for (int ch; i < n && (ch = read()) >= 0; ) buf[i++] = (char)ch;
    return i;
  }
};

// Opens the connection, sends the request and reads the headers. Returns the HTTP code (or -1);
// *length gets Content-Length, or -1 when the server didn't say.
static int raw_open(WiFiClientSecure& c, const NetRequest& r, int* length) {
  int hs = r.url.indexOf("://") + 3, ps = r.url.indexOf('/', hs);
  String host = r.url.substring(hs, ps), path = r.url.substring(ps);
  setup_client(c);
  if (!c.connect(host.c_str(), 443)) return -1;
  String q = String(r.form.length() ? "POST " : "GET ") + path + " HTTP/1.0\r\nHost: " + host +
             "\r\nUser-Agent: ESP32\r\nConnection: close\r\n";
  if (r.auth.length()) q += "Authorization: " + r.auth + "\r\n";
  if (r.form.length()) q += "Content-Type: application/x-www-form-urlencoded\r\nContent-Length: " + String((int)r.form.length()) + "\r\n";
  q += "\r\n";
  q += r.form;
  c.print(q);
  SocketReader rd{ c };
  char line[96];
  int code = -1;
  *length = -1;
  for (bool first = true;; first = false) {               // status line, then headers up to the empty line
    size_t n = 0;
    for (int ch; (ch = rd.read()) >= 0 && ch != '\n'; ) if (n < sizeof(line) - 1) line[n++] = (char)ch;
    line[n] = 0;
    if (first) { if (strncmp(line, "HTTP/", 5) || n < 12) return -1; code = atoi(line + 9); }
    else if (!strncasecmp(line, "content-length:", 15)) *length = atoi(line + 15);
    if (n == 0 || (n == 1 && line[0] == '\r')) break;
  }
  return code;
}

static int raw_way(const NetRequest& r, JsonDocument& doc, JsonDocument& filter) {
  WiFiClientSecure c;
  int len, code = raw_open(c, r, &len);
  if (code == 200 || (code >= 400 && code < 500)) {
    SocketReader rd{ c };
    DeserializationError e = deserializeJson(doc, rd, DeserializationOption::Filter(filter));
    if (e && code == 200) { snprintf(reply_err, sizeof(reply_err), "%s", e.c_str()); code = NET_BAD_REPLY; }
  }
  c.stop();
  return code;
}

// ---------------------------------------------------------------- connection check
static bool can_open(const char* host, int port) {
  WiFiClient t;
  bool ok = t.connect(host, port, 6000);
  t.stop();
  return ok;
}
static void diagnose(const String& url) {
  int hs = url.indexOf("://") + 3, ps = url.indexOf('/', hs);
  String host = url.substring(hs, ps);
  IPAddress ip;
  bool dns = WiFi.hostByName(host.c_str(), ip) && ip != IPAddress(0, 0, 0, 0);
  bool server = dns && can_open(host.c_str(), 443);
  bool other = can_open("www.google.com", 443);           // is it just this server, or everything?
  snprintf(net_diag, sizeof(net_diag), "name %s, server %s, web %s, signal %d, mem %uK/%uK",
           dns ? "ok" : "FAIL", server ? "ok" : "FAIL", other ? "ok" : "FAIL", (int)WiFi.RSSI(),
           (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
  Serial.printf("[net] check: %s\n", net_diag);
}

// ---------------------------------------------------------------- public
int net_json(const NetRequest& r, JsonDocument& doc, JsonDocument& filter) {
  int code = 0;
  for (int attempt = 0; attempt < 4; attempt++) {
    uint8_t how = attempt == 0 ? method : (method + attempt) % 3;   // the way that worked last, then the others
    net_set_stage("%s: way %u, try %d of 4", r.what, how + 1, attempt + 1);
    doc.clear();
    code = how == 2 ? raw_way(r, doc, filter) : http_way(how, r, doc, filter);
    if (code > 0 || code == NET_BAD_REPLY) {               // the server answered: this way works
      if (method != how) Serial.printf("[net] switching to way %u\n", how + 1);
      method = how;
    }
    if (code > 0) break;
    Serial.printf("[net] %s failed (%d), way %u, memory %u, largest block %u\n", r.what, code, how + 1,
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
    delay(1500);
  }
  if (code < 0 && code != NET_BAD_REPLY) { net_set_stage("%s: checking the connection", r.what); diagnose(r.url); }
  else if (code == NET_BAD_REPLY) snprintf(net_diag, sizeof(net_diag), "reply: %s, memory %uK / %uK", reply_err,
                                           (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
  else net_diag[0] = 0;
  net_set_stage("%s: answer %d", r.what, code);
  net_last_code = code;
  return code;
}

int net_download(const char* url, int max_bytes, NetSink sink, void* ctx) {
  uint8_t chunk[512];
  int got = 0;
  if (method == 2) {
    WiFiClientSecure c;
    NetRequest r{ "download", url, "", "" };
    int len, code = raw_open(c, r, &len);
    if (code != 200) { c.stop(); return code > 0 ? -code : -1; }
    if (len > max_bytes) { c.stop(); return -1; }
    SocketReader rd{ c };
    int want = len > 0 ? len : max_bytes;
    while (got < want) {
      size_t n = rd.readBytes((char*)chunk, min((int)sizeof(chunk), want - got));
      if (!n) break;
      if (!sink(ctx, chunk, n)) { got = -1; break; }
      got += n;
    }
    c.stop();
    return got > 0 && (len < 0 || got == len) ? got : -1;
  }
  HTTPClient http;
  http.setTimeout(8000);
  http.useHTTP10(true);
  WiFiClientSecure client;
  setup_client(client);
  if (!(method == 0 ? http.begin(client, url) : http.begin(url))) return -1;
  int code = http.GET();
  if (code != 200) { http.end(); return code > 0 ? -code : code; }
  int len = http.getSize();
  if (len > max_bytes) { http.end(); return -1; }
  WiFiClient* st = http.getStreamPtr();
  int want = len > 0 ? len : max_bytes;
  uint32_t t = millis();
  while (got < want && millis() - t < 8000) {
    int k = st->available() ? st->read(chunk, min((int)sizeof(chunk), want - got)) : 0;
    if (k > 0) {
      if (!sink(ctx, chunk, k)) { got = -1; break; }
      got += k; t = millis();
    }
    else if (len <= 0 && !st->connected()) break;           // no length given: the end is when the server closes
    else delay(2);
  }
  http.end();
  return got > 0 && (len <= 0 || got == len) ? got : -1;
}
