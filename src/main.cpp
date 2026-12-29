// Difuse: a 16x16 desk light with 27 displays, including robot eyes, an ant farm and your own drawing, photos and text, four games, a focus timer and night mode, on the LED panel, with a local web page.
// The panel starts switched off. The page draws the exact pixels it gets.
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_server.h>
#include <esp_ota_ops.h>
#include <Update.h>
#include <esp_random.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <lwip/sockets.h>
#include <sys/time.h>
#include <time.h>

#include "displays.h"
#include "express.h"
#include "touch.h"
#include "files.h"
#include "glow.h"
#include "page.h"
#include "panel.h"
#include "sky.h"
#include "secrets.h"  // WIFI_NAME, WIFI_PASSWORD and OTA_HASH
#ifndef OTA_HASH
#error "No update password yet. Run the one-time setup command first."
#endif

const char* VERSION_NAME = "0.57";

constexpr int TOUCH_PIN = 12;    // the hole marked 12, to the foil behind the circle on the back
constexpr int PANEL_PIN = 2;     // the hole marked 2, to the panel's DIN (green wire)
constexpr int BOARD_LED = 21;   // built-in color LED
const char* HOSTNAME = "difuse";                        // http://difuse.local
const char* TIME_ZONE = "CST6CDT,M3.2.0,M11.1.0";       // US Central, daylight saving included

Difuse difuse;
Panel panel;
bool panelFound = false, panelOn = false;
double testUntil = 0;           // the panel test runs until then
Preferences prefs;
// Night mode, in minutes after midnight
bool nightMode = false;
double fadeAt = 0;           // when the ambiance timer turns the light off, or 0
int floodSaved = 0xffffff;  // the floodlight's color
int nightFrom = 22 * 60, nightTo = 7 * 60;
// Where Difuse is, for sunrise and sunset. A rough guess until the page sets it.
std::atomic<float> latitude{40}, longitude{-90};
std::atomic<bool> placeSent{false};
SunTimes sun = {0, 0};
// Sent by fivepi every few seconds, see pi/
std::atomic<int> piLoad{0}, piTemp{0};
std::atomic<uint32_t> piHeard{0};
Cycle newCycle;                 // sent by the page, picked up by loop()
bool cycleSent = false;
uint8_t newDrawing[PIXELS * 3] = {};  // the newest drawing, also from the page
bool drawingSent = false;
uint8_t newPicture[PIXELS * 3] = {};  // what a game on the phone wants to show
bool pictureSent = false;
uint8_t newPhotos[MAX_PHOTOS][PIXELS * 3] = {};  // all the photos, whenever the page changes them
int newPhotoCount = 0, newPhotoShown = 0;
bool photosSent = false;
char newText[MAX_TEXT + 1] = "";      // a message to show
uint8_t newTextColor[3] = {0, 140, 255};
bool textSent = false;
std::atomic<bool> pageOpened{false};  // someone found the page
// The game, for the page to follow closely: state, round, how many are right so far, best
std::atomic<int> touchFeel{0};  // how light a touch counts. 0 is off.
std::atomic<int> touchNow{0};   // for the page: 100 is enough to count
std::atomic<int> heardNow[10];  // for the sounds on a phone
std::atomic<int> gameNow[5];
SemaphoreHandle_t lock;         // guards what the web server reads
// The last 2 seconds of frames, so the page can fetch several at once and play them smoothly
struct Frame { uint32_t ms; uint8_t pixels[PIXELS * 3]; };
constexpr int KEPT = 45;
Frame frames[KEPT];
uint32_t made = 0;              // how many frames so far; the next one goes in made % KEPT
int boardFps = 0;
String sharedStatus = "{}";

double seconds() { return esp_timer_get_time() / 1e6; }

// ---------- commands from the page ----------
struct ClockOrder { char text[140]; };  // like T,-1,300000,1,0,0|Tea
QueueHandle_t clockOrders;
struct Command { char what; int value; uint32_t when = 0; };  // when: for a tap, the moment it was made
QueueHandle_t commands;

// ---------- WiFi and updates ----------
// While an update comes in, the radio should do nothing else
std::atomic<uint32_t> updateMoved{0};  // when the update last got further
std::atomic<int> updateDone{0};        // out of 1000
std::atomic<bool> updatesReady{false};
bool updating() { uint32_t at = updateMoved; return at && millis() - at < 20000; }
float updateBright() { return fmaxf(0.3f, difuse.night ? fminf(difuse.brightness, difuse.nightBrightness) : difuse.brightness); }

// Saving a piece of the update pauses the whole board for a moment, which would scramble a picture on its way to
// the LEDs. The update calls this between two pieces, so the picture gets there whole. The LEDs then hold it,
// even through the restart at the end.
void onUpdateMoved(size_t got, size_t size) {
  static uint8_t picture[PIXELS * 3];
  static uint32_t drawnAt = 0;
  updateDone = size ? (int)(got * 1000.0f / size) : 0;
  updateMoved = millis() | 1;
  if (!panelOn || (got < size && millis() - drawnAt < 60)) return;
  drawnAt = millis();
  drawUpdate(picture, updateDone / 1000.0f, seconds(), updateBright());
  panel.showNow(picture);
}

// A new version is on trial until loop() says it works. Without this, the board would trust it right away.
extern "C" bool verifyRollbackLater() { return true; }

// Versions up to 0.34 used HomeSpan for Apple Home, and it turns away any update without its mark in this spot.
// This lets those versions install this one over WiFi.
extern "C" const __attribute__((section(".rodata_custom_desc"), used)) struct { char mark[32]; uint8_t spare[224]; } updateMark = {"HomeSpanMagicCookie##2022", {0}};

#include "health.h"
Health health;
std::atomic<int> troubleNow{0};  // the last thing it had to fix, kept through a restart

void joinWifi() {
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);  // with more than one router or extender, take the strongest
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  WiFi.setSleep(false);  // smoother page
}

void startUpdates() {
  asm volatile("" : : "r"(&updateMark));  // or the linker would drop the mark, since nothing reads it
  // setup.sh writes the hash as 0x and 64 digits. Without a good hash there are no WiFi updates, rather than open ones.
  static const char hash[] = OTA_HASH;
  if (strlen(hash) != 66 || strncmp(hash, "0x", 2) || strspn(hash + 2, "0123456789abcdef") != 64) { Serial.println("No update password, so no WiFi updates"); return; }
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setMdnsEnabled(false);  // the name is announced below, along with the page
  ArduinoOTA.setPasswordHash(hash + 2);
  ArduinoOTA.onStart([] { updateDone = 0; updateMoved = millis() | 1; });
  ArduinoOTA.onError([](ota_error_t) { updateMoved = 0; });  // back to the display right away
  Update.onProgress(onUpdateMoved);
  ArduinoOTA.begin();
  updatesReady = true;
}

std::atomic<bool> restarting{false};  // the touch spot was held for 10 seconds, or it has to fix itself
// Keeps Difuse on the WiFi and listens for updates, apart from the drawing so neither holds up the other
void networkTask(void*) {
  uint32_t triedAt = millis();
  bool announced = false, wasOnline = false;
  { Preferences note; note.begin("health"); troubleNow = note.getInt("last", 0); note.end(); }
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      triedAt = millis();
      if (!wasOnline) { wasOnline = true; health.joined(); }
      if (!announced) {
        announced = MDNS.begin(HOSTNAME);  // difuse.local
        if (announced) MDNS.addService("http", "tcp", 80);
        if (!updatesReady) startUpdates();
      }
    } else if (millis() - triedAt > 30000) {  // the WiFi usually comes back by itself. When it doesn't, start over.
      triedAt = millis();
      WiFi.disconnect();
      delay(200);
      joinWifi();
    }
    if (WiFi.status() != WL_CONNECTED) wasOnline = false;
    if (updatesReady) ArduinoOTA.handle();
    if (updating()) health.beatAt = millis();  // the display may pause during one
    else if (Health::Trouble what = health.look(millis(), wasOnline, (uint32_t)WiFi.gatewayIP(), made, heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT))) {
      troubleNow = what;
      Preferences note;
      note.begin("health"); note.putInt("last", what); note.putInt("count", note.getInt("count", 0) + 1); note.end();
      if (what == Health::WIFI_STUCK) { WiFi.disconnect(); delay(200); joinWifi(); wasOnline = false; }
      else if (what == Health::LOOP_STUCK) esp_restart();
      else { restarting = true; delay(8000); esp_restart(); }  // the main loop saves everything first and restarts by itself, unless it can't
    }
    delay(20);
  }
}

// ---------- nearby networks ----------
struct Station { uint8_t id[6]; String name; int rssi, channel; float tx, ty; };
Station stations[SLOTS];
std::atomic<uint32_t> heard[SLOTS];
std::atomic<uint32_t> heardAll;
bool scanning = false, listening = false;
double lastScan = -1e9;

// Runs for each WiFi data frame on our channel. It only counts them: nothing inside is read or kept.
void onFrame(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_DATA) return;
  const uint8_t* p = ((wifi_promiscuous_pkt_t*)buf)->payload;
  heardAll++;
  bool toRouter = p[1] & 1, fromRouter = p[1] & 2;
  if (toRouter && fromRouter) return;
  const uint8_t* id = toRouter ? p + 4 : fromRouter ? p + 10 : p + 16;
  for (int i = 0; i < SLOTS; i++)
    if (!memcmp(id, stations[i].id, 6)) { heard[i]++; return; }
}

void setListening(bool on) {
  if (on == listening) return;
  listening = on;
  if (on) {
    wifi_promiscuous_filter_t filter = {};
    filter.filter_mask = WIFI_PROMIS_FILTER_MASK_DATA;
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(onFrame);
  }
  esp_wifi_set_promiscuous(on);
}

// Keep the 8 strongest networks. One that's already shown keeps its place on the panel.
void takeScan(int count) {
  int pick[SLOTS], picked = 0;
  for (int i = 0; i < count; i++) {
    int at = picked < SLOTS ? picked++ : SLOTS;
    while (at > 0 && WiFi.RSSI(pick[at - 1]) < WiFi.RSSI(i)) { if (at < SLOTS) pick[at] = pick[at - 1]; at--; }
    if (at < SLOTS) pick[at] = i;
  }
  bool keep[SLOTS] = {}, placed[SLOTS] = {};
  int slotOf[SLOTS];
  for (int k = 0; k < picked; k++)
    for (int s = 0; s < SLOTS; s++)
      if (difuse.nets[s].used && !memcmp(WiFi.BSSID(pick[k]), stations[s].id, 6)) { keep[s] = placed[k] = true; slotOf[k] = s; }
  for (int k = 0; k < picked; k++) {
    if (placed[k]) continue;
    int s = 0;
    while (keep[s]) s++;
    keep[s] = true; slotOf[k] = s;
    memcpy(stations[s].id, WiFi.BSSID(pick[k]), 6);
    difuse.nets[s] = Net();  // starts at the center and drifts out
    heard[s] = 0;
  }
  for (int s = 0; s < SLOTS; s++) { difuse.nets[s].used = keep[s]; if (!keep[s]) memset(stations[s].id, 0, 6); }
  for (int k = 0; k < picked; k++) {
    int s = slotOf[k], i = pick[k];
    Station& n = stations[s];
    n.name = WiFi.SSID(i); n.rssi = WiFi.RSSI(i); n.channel = WiFi.channel(i);
    float strength = clamp01((n.rssi + 90) / 55.0f);
    float away = 6.6f - 3.9f * strength, turn = (s * 3 % SLOTS + 0.35f) / SLOTS * 2 * (float)M_PI;
    difuse.nets[s].strength = strength;
    n.tx = 7.5f + away * sinf(turn); n.ty = 7.5f - away * cosf(turn);
  }
}

void updateNetworks(double t, float dt) {
  bool online = WiFi.status() == WL_CONNECTED;
  bool showing = difuse.mode() == RUNNING && difuse.display() == WIFI_MAP;
  if (scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) { takeScan(n); WiFi.scanDelete(); }
    if (n != WIFI_SCAN_RUNNING) scanning = false;
  } else if (online && !updating() && t - lastScan > (showing ? 45 : 300)) {
    setListening(false);  // one radio, so it can't do both
    lastScan = t;
    scanning = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
  }
  setListening(online && showing && !scanning && !updating());

  uint32_t all = heardAll.exchange(0);
  difuse.traffic = fmaxf(difuse.traffic * expf(-dt * 3), all ? clamp01(0.15f + 0.12f * log2f(all)) : 0);
  for (int s = 0; s < SLOTS; s++) {
    Net& n = difuse.nets[s];
    uint32_t count = heard[s].exchange(0);
    n.energy = fmaxf(n.energy * expf(-dt * 3), count ? clamp01(0.25f + 0.15f * log2f(count)) : 0);
    if (n.used) { n.x += (stations[s].tx - n.x) * fminf(1, dt * 1.5f); n.y += (stations[s].ty - n.y) * fminf(1, dt * 1.5f); }
  }
}

// ---------- web server ----------
esp_err_t sendPage(httpd_req_t* r) {
  health.servedAt = millis();
  pageOpened = true;
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, PAGE, HTTPD_RESP_USE_STRLEN);
}
esp_err_t sendGlow(httpd_req_t* r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, GLOW, HTTPD_RESP_USE_STRLEN);
}
// The home screen icon, its manifest and the font. They rarely change, so phones may keep them for a day.
esp_err_t sendFile(httpd_req_t* r, const char* type, const uint8_t* data, size_t size) {
  httpd_resp_set_type(r, type);
  httpd_resp_set_hdr(r, "Cache-Control", "max-age=86400");
  return httpd_resp_send(r, (const char*)data, size);
}
esp_err_t sendIcon(httpd_req_t* r) { return sendFile(r, "image/png", ICON, sizeof ICON); }
esp_err_t sendFont(httpd_req_t* r) { return sendFile(r, "font/woff2", FONT, sizeof FONT); }
esp_err_t sendManifest(httpd_req_t* r) { return sendFile(r, "application/manifest+json", MANIFEST, sizeof MANIFEST); }
esp_err_t sendFrames(httpd_req_t* r) {  // GET /frames?after=MS sends every kept frame newer than that
  health.servedAt = millis();
  char query[40], v[16];
  uint32_t after = 0;
  if (httpd_req_get_url_query_str(r, query, sizeof query) == ESP_OK && httpd_query_key_value(query, "after", v, sizeof v) == ESP_OK)
    after = strtoul(v, nullptr, 10);
  httpd_resp_set_type(r, "application/octet-stream");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  static Frame batch[5];
  xSemaphoreTake(lock, portMAX_DELAY);
  uint32_t end = made, at = made > KEPT ? made - KEPT : 0;
  xSemaphoreGive(lock);
  while (at < end) {
    int n = 0;
    xSemaphoreTake(lock, portMAX_DELAY);
    if (made > KEPT && at < made - KEPT) at = made - KEPT;  // overwritten while we were sending
    for (; at < end && n < 5; at++) if (frames[at % KEPT].ms > after) batch[n++] = frames[at % KEPT];
    xSemaphoreGive(lock);
    if (n && httpd_resp_send_chunk(r, (const char*)batch, n * sizeof(Frame)) != ESP_OK) return ESP_FAIL;
  }
  return httpd_resp_send_chunk(r, nullptr, 0);
}
esp_err_t sendStatus(httpd_req_t* r) {
  health.servedAt = millis();
  xSemaphoreTake(lock, portMAX_DELAY);
  String copy = sharedStatus;
  xSemaphoreGive(lock);
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, copy.c_str(), copy.length());
}
esp_err_t takeCommand(httpd_req_t* r) {  // POST /do?c=d&v=1
  health.servedAt = millis();
  char query[40], c[4], v[12];
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "c", c, sizeof c) != ESP_OK)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Missing command");
  Command cmd = {c[0], httpd_query_key_value(query, "v", v, sizeof v) == ESP_OK ? atoi(v) : 0};
  xQueueSend(commands, &cmd, 0);
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t onOpen(httpd_handle_t, int socket) {  // send small replies right away instead of waiting to fill a packet
  int on = 1;
  setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
  return ESP_OK;
}
esp_err_t takePi(httpd_req_t* r) {  // POST /pi?load=37&temp=52
  char query[40], load[8], temp[8];
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "load", load, sizeof load) != ESP_OK ||
      httpd_query_key_value(query, "temp", temp, sizeof temp) != ESP_OK)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Missing load or temp");
  piLoad = constrain(atoi(load), 0, 100);
  piTemp = constrain(atoi(temp), 0, 120);
  piHeard = millis() | 1;
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t takePlace(httpd_req_t* r) {  // POST /place?lat=40&lon=-90
  char query[60], lat[16], lon[16];
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "lat", lat, sizeof lat) != ESP_OK ||
      httpd_query_key_value(query, "lon", lon, sizeof lon) != ESP_OK)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Missing lat or lon");
  char *latEnd, *lonEnd;
  float a = strtof(lat, &latEnd), o = strtof(lon, &lonEnd);
  if (latEnd == lat || *latEnd || lonEnd == lon || *lonEnd || !(a >= -65 && a <= 65 && o >= -180 && o <= 180)) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Not a place");
  latitude = a;
  longitude = o;
  placeSent = true;
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t takeCycle(httpd_req_t* r) {  // POST /cycle?v=0.1.60-1.0.15
  char query[400], v[340];
  Cycle c;
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "v", v, sizeof v) != ESP_OK || !c.read(v))
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Bad cycle");
  xSemaphoreTake(lock, portMAX_DELAY);
  newCycle = c;
  cycleSent = true;
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
// Takes 768 bytes: red, green, blue for each LED, row by row
esp_err_t takeLights(httpd_req_t* r, uint8_t* to, bool& sent) {
  uint8_t picture[PIXELS * 3];
  if (r->content_len != sizeof picture) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "A picture is 768 bytes");
  for (size_t got = 0; got < sizeof picture;) {
    int n = httpd_req_recv(r, (char*)picture + got, sizeof picture - got);
    if (n <= 0) return ESP_FAIL;  // the phone went away
    got += n;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(to, picture, sizeof picture);
  sent = true;
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t takeDrawing(httpd_req_t* r) { return takeLights(r, newDrawing, drawingSent); }    // POST /draw
esp_err_t takePicture(httpd_req_t* r) { return takeLights(r, newPicture, pictureSent); }  // POST /play
esp_err_t sendDrawing(httpd_req_t* r) {
  uint8_t picture[sizeof newDrawing];
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(picture, newDrawing, sizeof picture);
  xSemaphoreGive(lock);
  httpd_resp_set_type(r, "application/octet-stream");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, (const char*)picture, sizeof picture);
}
// POST /photos?show=1 takes every photo at once, 768 bytes each, and shows that one. No photos at all is fine too.
esp_err_t takePhotos(httpd_req_t* r) {
  static uint8_t photos[sizeof newPhotos];  // the server handles one request at a time
  size_t size = r->content_len;
  if (size % sizeof newPhotos[0] || size > sizeof photos) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Up to 6 photos of 768 bytes");
  for (size_t got = 0; got < size;) {
    int n = httpd_req_recv(r, (char*)photos + got, size - got);
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  char query[20], show[4];
  bool chosen = httpd_req_get_url_query_str(r, query, sizeof query) == ESP_OK && httpd_query_key_value(query, "show", show, sizeof show) == ESP_OK;
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(newPhotos, photos, size);
  newPhotoCount = size / sizeof newPhotos[0];
  newPhotoShown = chosen ? constrain(atoi(show), 0, MAX_PHOTOS - 1) : 0;
  photosSent = true;
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t sendPhotos(httpd_req_t* r) {
  static uint8_t photos[sizeof newPhotos];
  xSemaphoreTake(lock, portMAX_DELAY);
  size_t size = newPhotoCount * sizeof newPhotos[0];
  memcpy(photos, newPhotos, size);
  xSemaphoreGive(lock);
  httpd_resp_set_type(r, "application/octet-stream");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, (const char*)photos, size);
}
esp_err_t takeText(httpd_req_t* r) {  // POST /text?c=008cff with the message as the body. An empty one clears it.
  char query[20], c[8], *end, words[MAX_TEXT + 1] = "";
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "c", c, sizeof c) != ESP_OK)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Missing color");
  uint32_t color = strtoul(c, &end, 16);
  if (strlen(c) != 6 || *end || r->content_len > MAX_TEXT) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Up to 60 letters, and a color like 008cff");
  for (size_t got = 0; got < r->content_len;) {
    int n = httpd_req_recv(r, words + got, r->content_len - got);
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  for (char* p = words; *p; p++) if (*p < ' ' || *p > '~') *p = '?';
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(newText, words, sizeof newText);
  for (int i = 0; i < 3; i++) newTextColor[i] = color >> (16 - 8 * i);
  textSent = true;
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
char newName[TankSetup::LETTERS];
std::atomic<int> nameFor{-1};
esp_err_t takeName(httpd_req_t* r) {  // POST /name?n=0 with the orb's name as the body. An empty one clears it.
  char query[20], n[4], words[TankSetup::LETTERS] = "";
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "n", n, sizeof n) != ESP_OK || atoi(n) < 0 || atoi(n) > 2 || r->content_len >= sizeof words)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "An orb from 0 to 2, and up to 12 letters");
  for (size_t got = 0; got < r->content_len;) {
    int more = httpd_req_recv(r, words + got, r->content_len - got);
    if (more <= 0) return ESP_FAIL;
    got += more;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  memcpy(newName, words, sizeof newName);
  nameFor = atoi(n);
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
String whole(double v) { char text[24]; snprintf(text, sizeof text, "%.0f", v); return text; }  // for numbers that get big
String sharedClock;  // alarms, timers and the stopwatch, for the page. Times are in the board's own milliseconds.
esp_err_t sendClock(httpd_req_t* r) {
  health.servedAt = millis();
  xSemaphoreTake(lock, portMAX_DELAY);
  String copy = sharedClock;
  xSemaphoreGive(lock);
  copy += ",\"ms\":" + whole(seconds() * 1000) + "}";
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, copy.c_str(), copy.length());
}
esp_err_t takeClock(httpd_req_t* r) {  // POST /clock with an order as the body
  ClockOrder o = {};
  if (!r->content_len || r->content_len >= sizeof o.text) return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Not an order");
  for (size_t got = 0; got < r->content_len;) {
    int n = httpd_req_recv(r, o.text + got, r->content_len - got);
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  if (xQueueSend(clockOrders, &o, 0) != pdTRUE) return httpd_resp_send_err(r, HTTPD_500_INTERNAL_SERVER_ERROR, "Busy");
  return httpd_resp_send(r, "ok", 2);
}
esp_err_t sendHeard(httpd_req_t* r) {  // GET /heard, asked for a few times a second while a phone plays the sounds
  char text[120];
  int at = snprintf(text, sizeof text, "[");
  for (int i = 0; i < 10; i++) at += snprintf(text + at, sizeof text - at, i ? ",%d" : "%d", heardNow[i].load());
  snprintf(text + at, sizeof text - at, "]");
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, text, HTTPD_RESP_USE_STRLEN);
}
esp_err_t sendGame(httpd_req_t* r) {
  char text[100];
  snprintf(text, sizeof text, "{\"state\":%d,\"round\":%d,\"got\":%d,\"best\":%d,\"part\":%d}", gameNow[0].load(), gameNow[1].load(), gameNow[2].load(), gameNow[3].load(), gameNow[4].load());
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, text, HTTPD_RESP_USE_STRLEN);
}
Express express;
void expressTask(void*) {
  express.clock = [] { return (uint32_t)(seconds() * 1000); };
  express.onTap = [](int value, uint32_t ms) { Command c = {'X', value, ms}; xQueueSend(commands, &c, 0); };
  for (;;) { express.step(250); if (express.door < 0) delay(500); }
}
void startServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = 8192;
  config.max_uri_handlers = 24;
  config.lru_purge_enable = true;  // drop the oldest visitor instead of refusing a new one
  config.open_fn = onOpen;
  config.keep_alive_enable = true;  // notice phones that left without a word
  config.keep_alive_idle = 10; config.keep_alive_interval = 5; config.keep_alive_count = 3;
  config.send_wait_timeout = 3; config.recv_wait_timeout = 3;  // it answers one at a time, so a phone that's gone can't hold up the others for long
  httpd_handle_t server = nullptr;
  if (httpd_start(&server, &config) != ESP_OK) { Serial.println("Web server failed to start"); return; }
  auto route = [&](const char* path, httpd_method_t method, esp_err_t (*handler)(httpd_req_t*)) {
    httpd_uri_t u = {};
    u.uri = path; u.method = method; u.handler = handler;
    httpd_register_uri_handler(server, &u);
  };
  route("/", HTTP_GET, sendPage);
  route("/glow", HTTP_GET, sendGlow);
  route("/icon.png", HTTP_GET, sendIcon);
  route("/font.woff2", HTTP_GET, sendFont);
  route("/manifest.json", HTTP_GET, sendManifest);
  route("/frames", HTTP_GET, sendFrames);
  route("/status", HTTP_GET, sendStatus);
  route("/do", HTTP_POST, takeCommand);
  route("/cycle", HTTP_POST, takeCycle);
  route("/draw", HTTP_GET, sendDrawing);
  route("/draw", HTTP_POST, takeDrawing);
  route("/photos", HTTP_GET, sendPhotos);
  route("/photos", HTTP_POST, takePhotos);
  route("/text", HTTP_POST, takeText);
  route("/game", HTTP_GET, sendGame);
  route("/heard", HTTP_GET, sendHeard);
  route("/play", HTTP_POST, takePicture);
  route("/pi", HTTP_POST, takePi);
  route("/place", HTTP_POST, takePlace);
  route("/name", HTTP_POST, takeName);
  route("/clock", HTTP_GET, sendClock);
  route("/clock", HTTP_POST, takeClock);
}

String quoted(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') o += '\\';
    o += (uint8_t)c < 32 ? ' ' : c;
  }
  return o + "\"";
}

void shareClock(double t) {
  const Clocks& c = difuse.clocks;
  auto ending = [](const Ending& e) { return "[" + String((int)e.style) + "," + String(e.rgb[0] << 16 | e.rgb[1] << 8 | e.rgb[2]) + "," + String((int)e.lasts) + "]"; };
  auto ms = [](double s) { return whole(s * 1000); };
  String j = "{\"rev\":" + whole(c.rev) + ",\"alarms\":[";
  bool first = true;
  for (int i = 0; i < Clocks::ALARMS; i++) {
    auto& a = c.s.alarm[i];
    if (!a.used) continue;
    j += String(first ? "" : ",") + "{\"i\":" + String(i) + ",\"on\":" + String((int)a.on) + ",\"h\":" + String((int)a.hour) + ",\"m\":" + String((int)a.minute) + ",\"days\":" + String((int)a.days);
    j += ",\"due\":" + whole(a.due) + ",\"snoozed\":" + whole(a.snoozed) + ",\"end\":" + ending(a.end) + ",\"name\":" + quoted(a.name) + "}";
    first = false;
  }
  j += "],\"timers\":[";
  first = true;
  for (int i = 0; i < Clocks::TIMERS; i++) {
    auto& k = c.s.timer[i];
    if (!k.state) continue;
    j += String(first ? "" : ",") + "{\"i\":" + String(i) + ",\"state\":" + String((int)k.state) + ",\"total\":" + whole(k.total) + ",\"ends\":" + ms(t + c.timerLeft(i, t)) + ",\"left\":" + ms(c.timerLeft(i, t));
    j += ",\"end\":" + ending(k.end) + ",\"name\":" + quoted(k.name) + "}";
    first = false;
  }
  j += "],\"watch\":{\"on\":" + String((int)c.s.watch.running) + ",\"ms\":" + ms(c.watched(t)) + ",\"at\":" + ms(t) + ",\"laps\":[";
  for (int i = 0; i < c.s.watch.laps; i++) j += (i ? "," : "") + whole(c.s.watch.lap[i]);
  j += "]}";
  xSemaphoreTake(lock, portMAX_DELAY);
  sharedClock = j;
  xSemaphoreGive(lock);
}

std::atomic<int> wifiDrops{0};  // times it lost WiFi since it started
bool proven = false;  // this version has run well enough to keep

void shareStatus(bool timeKnown) {
  static size_t usual = 1024;
  String j;
  j.reserve(usual + 200);  // in one piece, instead of growing through memory a hundred times
  j += "{\"display\":" + String((int)difuse.display()) + ",\"mode\":" + String((int)difuse.mode());
  j += ",\"cycling\":" + String(difuse.cycling ? "true" : "false") + ",\"bright\":" + String((int)lroundf(difuse.brightness * 100));
  j += ",\"watts\":" + String((panelOn ? panel.amps + 0.2f : difuse.amps) * 5, 1) + ",\"time\":" + String(timeKnown ? "true" : "false");
  j += ",\"hue\":" + String((int)difuse.hue) + ",\"sat\":" + String((int)difuse.saturation);
  j += ",\"channel\":" + String(WiFi.channel()) + ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"version\":" + quoted(VERSION_NAME) + ",\"slot\":" + quoted(esp_ota_get_running_partition()->label);
  j += ",\"up\":" + String((int)seconds()) + ",\"proven\":" + String(proven ? "true" : "false");
  char cycle[340];
  difuse.cycle.write(cycle, sizeof cycle);
  j += ",\"cycle\":\"" + String(cycle) + "\",\"follow\":" + String(difuse.followColor ? "true" : "false");
  j += ",\"timer\":" + String((int)ceilf(difuse.timerLeft(seconds()))) + ",\"timerShown\":" + String(difuse.showingTimer() ? 1 : 0);
  j += ",\"party\":" + String(difuse.party ? 1 : 0) + ",\"game\":" + String(difuse.game == NO_GAME ? 0 : difuse.game == PICTURE ? 200 : difuse.arcade() ? 201 + difuse.game - STACKER : difuse.gameRound + 1);
  char textColor[8];
  snprintf(textColor, sizeof textColor, "%02x%02x%02x", difuse.textColor[0], difuse.textColor[1], difuse.textColor[2]);
  j += ",\"text\":" + quoted(difuse.text) + ",\"textColor\":" + quoted(textColor);
  j += ",\"eyes\":" + String((int)difuse.eyeKind) + ",\"focusEyes\":" + String(difuse.focusEyes ? 1 : 0) + ",\"peek\":" + String(difuse.peeks) + ",\"digital\":" + String(difuse.digital ? 1 : 0) + ",\"touch\":" + String(touchFeel.load()) + ",\"touching\":" + String(touchNow.load());
  // For finding out why it stopped answering, if it ever does
  j += ",\"free\":" + String((int)esp_get_free_heap_size()) + ",\"least\":" + String((int)esp_get_minimum_free_heap_size());
  j += ",\"block\":" + String((int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)) + ",\"fixed\":" + String(troubleNow.load());
  j += ",\"drops\":" + String(wifiDrops.load()) + ",\"why\":" + String((int)esp_reset_reason());
  j += ",\"photos\":" + String(difuse.photoCount) + ",\"address\":" + String(difuse.greeting ? 1 : 0);
  j += ",\"night\":" + String(nightMode ? 1 : 0) + ",\"updating\":" + String(updating() ? updateDone / 10 : -1);
  j += ",\"tune\":[";
  for (int i = 0; i < TUNES; i++) j += (i ? "," : "") + String((int)difuse.tune[i]);
  j += "],\"fadeIn\":" + String(fadeAt ? std::max(1, (int)(fadeAt - seconds())) : 0);
  const LavaSetup& lava = difuse.lava;
  j += ",\"lava\":[";
  for (auto& c : lava.rgb) j += String(c[0] << 16 | c[1] << 8 | c[2]) + ",";
  j += String((int)lava.blobs) + "," + String((int)lava.size) + "," + String((int)lava.speed) + "," + String((int)lava.heat) + "," + String((int)lava.glow) + "," + String((int)lava.drift) + "]";
  const Clocks& clocks = difuse.clocks;
  j += ",\"clock\":" + whole(clocks.rev) + ",\"watchShown\":" + String(difuse.showingWatch() ? 1 : 0) + ",\"smooth\":" + String(difuse.secondsLook) + ",\"compact\":" + String(difuse.compact ? 1 : 0);
  j += ",\"ring\":" + String((int)clocks.ring.kind) + ",\"ringIs\":" + String(clocks.ring.index) + ",\"ringStyle\":" + String((int)clocks.ring.end.style) + ",\"ringEarly\":" + String(clocks.early(seconds()) ? 1 : 0) + ",\"ringName\":" + quoted(clocks.ringName());
  j += ",\"border\":" + String(difuse.border) + ",\"demo\":" + String((int)ceilf(difuse.demoLeft(seconds()))) + ",\"demoWaits\":" + String(difuse.demoWaits(seconds()) ? 1 : 0) + ",\"demoIs\":" + String(difuse.demo);
  const Tank& orbs = difuse.orbs;
  j += ",\"orbs\":{\"count\":" + String((int)orbs.set.count) + ",\"pace\":" + String((int)orbs.set.pace) + ",\"tail\":" + String((int)orbs.set.tail) + ",\"undo\":" + String(orbs.canUndo ? 1 : 0) + ",\"one\":[";
  for (int n = 0; n < 3; n++) {  // color, size, bold, lively, social, what it's doing, with whom, mood, hours old or -1 when grown, favorite place, time and friend
    auto& o = orbs.set.one[n];
    char text[100];
    uint32_t born = orbs.set.bornAt(n);
    int old = !born || orbs.grow[n] >= 1 ? -1 : born == Tank::OLD || !orbs.now ? 0 : (int)((orbs.now - born) / 3600);
    snprintf(text, sizeof text, "%s[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]", n ? "," : "", o.rgb[0] << 16 | o.rgb[1] << 8 | o.rgb[2], o.size, o.bold, o.lively, o.social, orbs.ready ? orbs.orb[n].act : 0, orbs.ready ? orbs.orb[n].with : -1, orbs.ready ? orbs.feeling(n) : 0, old, orbs.ready ? orbs.lovesPlace(n) : -1, orbs.ready ? orbs.lovesTime(n) : -1, orbs.ready ? orbs.lovesFriend(n) : -1);
    j += text;
  }
  j += "],\"bond\":[";
  for (int k = 0; k < 3; k++) j += (k ? "," : "") + String((int)lroundf(orbs.ready ? orbs.bond[k] * 100 : orbs.set.bond[k]));
  j += "],\"toy\":" + String((int)orbs.set.toy) + ",\"names\":[";
  for (int n = 0; n < 3; n++) j += (n ? "," : "") + quoted(orbs.set.name[n]);
  j += "]}";
  j += ",\"flood\":" + String(difuse.flood[0] << 16 | difuse.flood[1] << 8 | difuse.flood[2]) + ",\"warmth\":" + String(difuse.warmth);
  j += ",\"redTint\":" + String(difuse.redTint ? 1 : 0);
  j += ",\"nightNow\":" + String(difuse.night ? 1 : 0) + ",\"nightFrom\":" + String(nightFrom) + ",\"nightTo\":" + String(nightTo);
  j += ",\"nightBright\":" + String((int)lroundf(difuse.nightBrightness * 100));
  j += ",\"piKnown\":" + String(difuse.piKnown ? "true" : "false") + ",\"piLoad\":" + String(piLoad.load()) + ",\"piTemp\":" + String(piTemp.load());
  if (difuse.skyKnown) {
    double utc = time(nullptr);
    j += ",\"rise\":" + String((long)sun.rise) + ",\"set\":" + String((long)sun.set) + ",\"moon\":" + String(difuse.moon, 1);
    j += ",\"full\":" + String((long)nextPhase(utc, 180)) + ",\"new\":" + String((long)nextPhase(utc, 0));
  }
  j += ",\"lat\":" + String(latitude.load(), 2) + ",\"lon\":" + String(longitude.load(), 2);
  j += ",\"panel\":" + String(!panelFound ? 2 : panelOn ? 1 : 0) + ",\"test\":" + String(seconds() < testUntil ? 1 : 0);
  j += ",\"turns\":" + String((int)panel.layout.turns) + ",\"mirror\":" + String((int)panel.layout.mirror);
  j += ",\"zigzag\":" + String((int)panel.layout.zigzag) + ",\"red\":" + String((int)panel.layout.redFirst);
  j += ",\"fps\":" + String(boardFps);
  j += ",\"nets\":[";
  bool first = true;
  for (int s = 0; s < SLOTS; s++) {
    if (!difuse.nets[s].used) continue;
    if (!first) j += ",";
    first = false;
    j += "{\"name\":" + quoted(stations[s].name) + ",\"rssi\":" + String(stations[s].rssi) + ",\"ch\":" + String(stations[s].channel) + "}";
  }
  j += "]}";
  xSemaphoreTake(lock, portMAX_DELAY);
  usual = j.length();
  sharedStatus = j;
  xSemaphoreGive(lock);
}

// ---------- WiFi connection ----------
void onWifi(WiFiEvent_t event, WiFiEventInfo_t info) {
  static bool was = false;
  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    was = true;
    Serial.println("\nConnected. Open http://" + String(HOSTNAME) + ".local  or  http://" + WiFi.localIP().toString());
  } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    if (was) wifiDrops++;
    was = false;
    int why = info.wifi_sta_disconnected.reason;
    Serial.print("Not connected, reason " + String(why));
    if (why == 201) Serial.print(": can't find that network. Check the name, and that it has 2.4 GHz (this board has no 5 GHz)");
    if (why == 2 || why == 15 || why == 202 || why == 204) Serial.print(": the password looks wrong");
    Serial.println();
  }
}

// The touch spot: tap for the next display, tap twice for a feeling, hold to sleep. Off until it's switched on in
// Settings, because a pin with nothing on it picks up anything.
TouchSpot touch;
void checkTouch(double t) {
  static int was = 0;
  int feel = touchFeel;
  if (feel != was) { was = feel; touch.feel = feel; touch.restart(); touchNow = 0; }
  if (!feel || updating()) { difuse.restartRing = 0; return; }
  TouchSpot::Event e = touch.feed(touchRead(TOUCH_PIN), t);
  touchNow = constrain((int)(touch.strength * 100), 0, 999);
  difuse.restartRing = fmaxf(0, fminf(1, (touch.heldFor() - 3) / (TouchSpot::LONG - 3)));  // fills up as a warning. Letting go stops it.
  if (e == TouchSpot::LONG_HOLD) { restarting = true; return; }
  if (difuse.arcade() && !difuse.arcadeOver() && !difuse.clocks.ringing()) {  // it's a button for the games, too
    if (touch.justPressed) { difuse.stillPlaying(t); if (difuse.game == STACKER || difuse.game == BLOCKS) difuse.playArcade(difuse.game == STACKER ? 0 : 2); }
    return;
  }
  if (e == TouchSpot::NOTHING) return;
  auto tell = [](char what) { Command c = {what, 0}; xQueueSend(commands, &c, 0); };  // the same as the page's buttons
  if (difuse.clocks.ringing()) {  // timers stop with any touch. An alarm snoozes with one tap, and only stops with two.
    if (difuse.clocks.ring.kind == Clocks::ALARM && e != TouchSpot::DOUBLE_TAP) difuse.clocks.snooze(t); else difuse.clocks.stop(t);
    return;
  }
  if (difuse.party || difuse.demo) { if (e == TouchSpot::TAP) tell('p'); return; }
  if (difuse.mode() != RUNNING) { difuse.wake(t); return; }
  if (e == TouchSpot::HOLD) tell('o');
  if (e == TouchSpot::DOUBLE_TAP) difuse.react((Act)(LOVE + esp_random() % (COOL - LOVE + 1)), t);
  if (e == TouchSpot::TAP && difuse.game == NO_GAME) { if (difuse.showingTimer() || difuse.showingWatch()) difuse.pick(difuse.display(), t); else difuse.next(t); }
}

// The ant farm, kept through restarts. While it was off, the ants went on digging.
struct SavedAnts { uint32_t at; uint8_t age[Ants::DEEP][N]; };
uint32_t antsLeftAt = 0;   // when the saved farm was saved, until the time since then has been dug
void loadAnts() {
  SavedAnts saved = {};
  difuse.ants.dice = esp_random() | 1;
  size_t got = prefs.getBytes("ants", &saved, sizeof saved);
  // Version 0.28 saved 13 rows, and those still fit
  if (got != sizeof saved && got != 4 + 13 * N) { difuse.ants.found(esp_random()); return; }
  memcpy(difuse.ants.age, saved.age, sizeof saved.age);
  difuse.ants.settle();
  antsLeftAt = saved.at;
}
void saveAnts() {
  SavedAnts saved;
  saved.at = time(nullptr);
  memcpy(saved.age, difuse.ants.age, sizeof saved.age);
  prefs.putBytes("ants", &saved, sizeof saved);
  difuse.ants.changed = false;
}

int savedBest = 0, savedStack = 0, savedBlocks = 0, savedCups = 0;  // the best scores
bool partyOver = false;   // someone ended the New Year's fireworks early

void useDrawing() {
  memcpy(difuse.drawing, newDrawing, sizeof newDrawing);
  difuse.drawn = false;
  for (uint8_t v : newDrawing) if (v) difuse.drawn = true;
}

void usePhotos() {
  memcpy(difuse.photos, newPhotos, sizeof newPhotos);
  difuse.photoCount = newPhotoCount;
}
// Saves only the photos that changed, since flash wears out with every write
void savePhotos() {
  static uint8_t saved[PIXELS * 3];
  for (int i = 0; i < difuse.photoCount; i++) {
    char key[20];
    snprintf(key, sizeof key, "photo%d", i);
    if (prefs.getBytes(key, saved, sizeof saved) != sizeof saved || memcmp(saved, difuse.photos[i], sizeof saved)) prefs.putBytes(key, difuse.photos[i], sizeof saved);
  }
  prefs.putInt("photos", difuse.photoCount);
}

void useText() {
  memcpy(difuse.textColor, newTextColor, sizeof newTextColor);
  difuse.setText(newText);
}

bool met = false;          // someone has opened the page at least once, so the address isn't needed anymore
double addressUntil = 0;   // the page asked to see the address

void setup() {
  Serial.begin(115200);
  lock = xSemaphoreCreateMutex();
  commands = xQueueCreate(16, sizeof(Command));
  clockOrders = xQueueCreate(8, sizeof(ClockOrder));
  prefs.begin("reactor");  // the old name. Changing it would lose the saved settings.
  difuse.brightness = prefs.getInt("bright", 70) / 100.0f;
  difuse.hue = prefs.getInt("hue", 207);
  if (difuse.hue == 5) difuse.hue = 0;  // what Red was before 0.48
  difuse.saturation = prefs.getInt("sat", 100);
  latitude = prefs.getFloat("lat", latitude);
  longitude = prefs.getFloat("lon", longitude);
  nightMode = prefs.getInt("night", 0);
  nightFrom = prefs.getInt("nightFrom", nightFrom);
  nightTo = prefs.getInt("nightTo", nightTo);
  difuse.nightBrightness = prefs.getInt("nightBright", 20) / 100.0f;
  difuse.followColor = prefs.getInt("follow", 0);
  difuse.cycle.read(prefs.getString("cycle", "").c_str());  // keeps the usual cycle if nothing is saved

  difuse.gameBest = savedBest = prefs.getInt("best", 0);
  difuse.stackBest = savedStack = prefs.getInt("best2", 0);
  difuse.blocksBest = savedBlocks = prefs.getInt("best3", 0);
  difuse.cupsBest = savedCups = prefs.getInt("best4", 0);
  if (prefs.getBytes("drawing", newDrawing, sizeof newDrawing) == sizeof newDrawing) useDrawing();
  for (int n = constrain((int)prefs.getInt("photos", 0), 0, MAX_PHOTOS); newPhotoCount < n; newPhotoCount++) {
    char key[20];
    snprintf(key, sizeof key, "photo%d", newPhotoCount);
    if (prefs.getBytes(key, newPhotos[newPhotoCount], sizeof newPhotos[0]) != sizeof newPhotos[0]) break;
  }
  usePhotos();
  strncpy(newText, prefs.getString("text", "").c_str(), MAX_TEXT);
  prefs.getBytes("textColor", newTextColor, sizeof newTextColor);
  useText();
  met = prefs.getInt("met", 0);
  difuse.eyeKind = (EyeKind)constrain(prefs.getInt("eyeKind", ROBOT), 0, EYE_KINDS - 1);
  difuse.focusEyes = prefs.getInt("focusEyes", 1);
  touchFeel = constrain(prefs.getInt("touch", 0), 0, 4);
  difuse.digital = prefs.getInt("digital", 0);
  difuse.redTint = prefs.getInt("redTint", 0);
  difuse.warmth = constrain(prefs.getInt("warmth", 50), 0, 100);
  difuse.border = constrain(prefs.getInt("border", 0), -1, 0xffffff);
  prefs.getBytes("tune", difuse.tune, sizeof difuse.tune);
  {
    static Clocks::Saved saved;  // too big for the stack
    if (prefs.getBytes("clock", &saved, sizeof saved) == sizeof saved) difuse.clocks.load(saved, seconds());
  }
  difuse.secondsLook = constrain(prefs.getInt("smooth", 0), 0, 2);
  difuse.compact = prefs.getInt("compact", 0);
  LavaSetup lava;
  if (prefs.getBytes("lava", &lava, sizeof lava) == sizeof lava && lava.fine()) difuse.lava = lava;
  TankSetup orbs;
  if (prefs.getBytes("orbs", &orbs, sizeof orbs) >= 27 && orbs.fine()) difuse.orbs.set = orbs;  // 27 is a save from 0.50
  for (auto& v : difuse.tune) v = std::min<uint8_t>(v, 100);
  floodSaved = prefs.getInt("flood", 0xffffff);
  for (int k = 0; k < 3; k++) difuse.flood[k] = floodSaved >> (16 - 8 * k);
  int peek = constrain(prefs.getInt("peek", 2), 0, 3);

  WiFi.onEvent(onWifi);
  // Black pictures go out from the start, even with the panel switched off. That keeps stray signals from lighting
  // it, and it means a driver problem shows up while an update is still on trial.
  panel.layout = Layout::unpack(prefs.getInt("layout", Layout().pack()));
  panelOn = prefs.getInt("panelOn", 0);
  panelFound = panel.begin(PANEL_PIN);
  if (!panelFound) Serial.println("Could not start the LED panel driver");

  joinWifi();
  configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
  startServer();
  difuse.shuffle(esp_random());
  loadAnts();
  difuse.setPeeks(peek);
  difuse.wake(seconds());
  xTaskCreatePinnedToCore(expressTask, "express", 5120, nullptr, 6, nullptr, 0);  // ahead of the web server
  xTaskCreatePinnedToCore(networkTask, "network", 10240, nullptr, 1, nullptr, 0);
}

void loop() {
  static double last = seconds(), lastStatus = 0, saveAt = 0, saveDrawingAt = 0, savePhotosAt = 0, onlineAt = 0;
  double t = seconds();
  float dt = fminf(0.1f, (float)(t - last));
  last = t;

  ClockOrder order;
  while (xQueueReceive(clockOrders, &order, 0) == pdTRUE) {
    if (order.text[0] != 'V' && order.text[0] != 'R') difuse.endDemo(t);
    difuse.clocks.order(order.text, t);
    if (order.text[0] == 'T') difuse.showOver(Difuse::ON_TIMER, t);
    if (order.text[0] == 'W' && atoi(order.text + 2)) difuse.showOver(Difuse::ON_WATCH, t);
    if (order.text[0] == 'S') difuse.showOver(atoi(order.text + 2) ? Difuse::ON_WATCH : Difuse::ON_TIMER, t);
  }

  Command c;
  while (xQueueReceive(commands, &c, 0) == pdTRUE) {
    if (c.what == 'O') { if (c.value) difuse.startDemo(c.value, t); else difuse.endDemo(t); continue; }
    if (difuse.demo && c.what != 'b' && c.what != 'K') {  // touching anything ends the demo
      difuse.endDemo(t);
      if (c.what == 'p') continue;
    }
    bool other = c.what == 'd' || c.what == 'f' || c.what == 'I' || c.what == 'a' || c.what == 'p' || (c.what == 'o' && !c.value) || (c.what == 'S' && c.value);
    if (other && (difuse.party || difuse.game != NO_GAME)) {  // choosing something else ends the fireworks or the game
      if (difuse.party) partyOver = true;
      difuse.party = false;
      difuse.endGame();
      if (c.what == 'p') continue;  // a tap on the panel only ends it
    }
    if (c.what == 'G') {
      if (c.value > 1) { difuse.wake(t); difuse.startArcade((GameState)constrain(STACKER + c.value - 2, STACKER, CUPS), t); }
      else if (c.value) difuse.startGame(t);
      else difuse.endGame();
    }
    if (c.what == 'X') difuse.playArcade(c.value, c.when ? (int32_t)((uint32_t)(seconds() * 1000) - c.when) / 1000.0f : 0);
    if (c.what == 'Q' && difuse.mode() == RUNNING) difuse.ask(c.value, t);
    if (c.what == 'H') difuse.press(c.value, t);
    if (c.what == 'A') addressUntil = c.value ? t + 25 : 0;  // twice around
    if (c.what == 'I' && difuse.photoCount) { difuse.cycling = false; difuse.wake(t); difuse.pick(PHOTOS, t); difuse.showPhoto(constrain(c.value, 0, MAX_PHOTOS - 1), t); }
    if (c.what == 'E' && c.value > 0 && c.value < ACTS && difuse.mode() == RUNNING) difuse.react((Act)c.value, t);
    if (c.what == 'C') { difuse.eyeKind = (EyeKind)constrain(c.value, 0, EYE_KINDS - 1); prefs.putInt("eyeKind", difuse.eyeKind); }
    if (c.what == 'B') { difuse.focusEyes = c.value; prefs.putInt("focusEyes", difuse.focusEyes); }
    if (c.what == 'J') { int v = constrain(c.value, 0, 3); difuse.setPeeks(v); prefs.putInt("peek", v); }
    if (c.what == 'K') difuse.stillPlaying(t);
    if (c.what == 'D') { difuse.digital = c.value; prefs.putInt("digital", difuse.digital); }
    if (c.what == 'Y') { touchFeel = constrain(c.value, 0, 4); prefs.putInt("touch", touchFeel); }
    if (c.what == 'd' && c.value >= 0 && c.value < DISPLAYS) { difuse.cycling = false; difuse.wake(t); difuse.pick((Display)c.value, t); }
    if (c.what == 'f') {  // the floodlight, in a color like 16711680 for red
      int v = constrain(c.value, 1, 0xffffff);
      for (int k = 0; k < 3; k++) difuse.flood[k] = v >> (16 - 8 * k);
      if (v != floodSaved) prefs.putInt("flood", floodSaved = v);
      difuse.cycling = false; difuse.wake(t); difuse.pick(FLOOD, t);
    }
    if (c.what == 'm' && c.value >= 0 && c.value / 1000 < TUNES) { difuse.tune[c.value / 1000] = std::min(100, c.value % 1000); saveAt = t + 2; }  // 5080 sets slider 5 to 80
    if (c.what == 'l') difuse.strike();
    if (c.what == 'i') { difuse.lava.change(c.value / 1000, c.value % 1000); saveAt = t + 2; }  // 2080 sets the lava's speed to 80
    if (c.what == 'r' && c.value >= 0 && c.value >> 24 < 3) { for (int k = 0; k < 3; k++) difuse.lava.rgb[c.value >> 24][k] = c.value >> (16 - 8 * k); saveAt = t + 2; }
    if (c.what == 'g') { difuse.orbs.change(c.value / 1000, c.value % 1000); saveAt = t + 2; }  // 21080 makes the second orb bolder
    if (c.what == 'c') { difuse.orbs.paint(c.value >> 24, c.value & 0xffffff); saveAt = t + 2; }
    if (c.what == 'n' && difuse.display() == ORBARIUM && c.value >= 0 && c.value < PIXELS) difuse.orbs.feed(c.value % N, c.value / N);
    if (c.what == 'j' || (c.what == 'g' && c.value / 1000 == 4)) difuse.orbs.now = time(nullptr) > 1700000000 ? time(nullptr) : 0;
    if (c.what == 'j') { if (c.value) difuse.orbs.surprise(); else difuse.orbs.undo(); saveAt = t + 2; }
    if (c.what == 'z') fadeAt = c.value > 0 ? t + std::min(c.value, 240) * 60 : 0;
    if (c.what == 'e') { difuse.border = constrain(c.value, -1, 0xffffff); saveAt = t + 2; }
    if (c.what == 'w') { difuse.warmth = constrain(c.value, 0, 100); saveAt = t + 2; }
    if (c.what == 'a') { difuse.cycling = true; difuse.wake(t); difuse.pick(difuse.display(), t); }
    if (c.what == 'p') difuse.toggle(t);
    if (c.what == 'b') { difuse.brightness = constrain(c.value, 5, 100) / 100.0f; saveAt = t + 2; }
    if (c.what == 'o') { if (c.value) difuse.wake(t); else difuse.sleep(t); }
    if (c.what == 'h' || c.what == 'k') { difuse.hue = constrain(c.value, 0, 360); saveAt = t + 2; }
    if (c.what == 's') { difuse.saturation = constrain(c.value, 0, 100); saveAt = t + 2; }
    if (c.what == 'P') { panelOn = c.value; prefs.putInt("panelOn", panelOn); }
    if (c.what == 'S') { if (c.value > 0) { difuse.stopTimer(); difuse.clocks.startTimer(-1, constrain(c.value, 1, 180) * 60000, Ending(), "", t); difuse.showOver(Difuse::ON_TIMER, t); } else difuse.stopTimer(); }
    if (c.what == 'q') { difuse.secondsLook = constrain(c.value, 0, 2); prefs.putInt("smooth", difuse.secondsLook); }
    if (c.what == 't') { difuse.compact = c.value; prefs.putInt("compact", difuse.compact); }
    if (c.what == 'N') { nightMode = c.value; prefs.putInt("night", nightMode); }
    if (c.what == 'R') { difuse.redTint = c.value; prefs.putInt("redTint", difuse.redTint); }
    if (c.what == 'U') { nightFrom = constrain(c.value, 0, 1439); prefs.putInt("nightFrom", nightFrom); }
    if (c.what == 'V') { nightTo = constrain(c.value, 0, 1439); prefs.putInt("nightTo", nightTo); }
    if (c.what == 'W') { int v = constrain(c.value, 10, 60); difuse.nightBrightness = v / 100.0f; prefs.putInt("nightBright", v); }
    if (c.what == 'F') { difuse.followColor = c.value; prefs.putInt("follow", difuse.followColor); }
    if (c.what == 'T') testUntil = c.value ? t + 600 : 0;
    if (c.what == 'L') { panel.layout = Layout::unpack(c.value); prefs.putInt("layout", panel.layout.pack()); }
    if (c.what == 'k') difuse.saturation = 100;  // the page's slider picks a full color
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  checkTouch(t);
  bool changed = cycleSent;
  if (changed) { difuse.cycle = newCycle; cycleSent = false; }
  bool drew = drawingSent;
  if (drew) { useDrawing(); drawingSent = false; }
  bool played = pictureSent;
  if (played) { memcpy(difuse.picture, newPicture, sizeof newPicture); pictureSent = false; }
  bool pictured = photosSent;
  int photoShown = newPhotoShown;
  if (pictured) { usePhotos(); photosSent = false; }
  bool wrote = textSent;
  if (wrote) { useText(); textSent = false; }
  xSemaphoreGive(lock);
  if (changed) {
    char text[340];
    difuse.cycle.write(text, sizeof text);
    prefs.putString("cycle", text);
  }
  if (played && !difuse.party) difuse.showPicture(t);
  if (drew) {  // drawing puts the drawing on the panel, whatever was there
    saveDrawingAt = t + 3;
    difuse.endGame();
    difuse.cycling = false;
    difuse.wake(t);
    if (difuse.display() != DRAWING || difuse.over != Difuse::PLAIN) difuse.pick(DRAWING, t);
  }
  if (saveDrawingAt && (t > saveDrawingAt || restarting)) { prefs.putBytes("drawing", difuse.drawing, sizeof difuse.drawing); saveDrawingAt = 0; }
  if (pictured) {
    savePhotosAt = t + 3;
    if (difuse.photoCount) {
      difuse.endGame();
      difuse.cycling = false;
      difuse.wake(t);
      if (difuse.display() != PHOTOS || difuse.over != Difuse::PLAIN) difuse.pick(PHOTOS, t);
      difuse.showPhoto(photoShown, t);
    } else if (difuse.display() == PHOTOS) difuse.show(CLOCK, t);  // the last one is gone
  }
  if (savePhotosAt && (t > savePhotosAt || restarting)) { savePhotos(); savePhotosAt = 0; }
  if (wrote) {
    prefs.putString("text", difuse.text);
    prefs.putBytes("textColor", difuse.textColor, sizeof difuse.textColor);
    if (difuse.text[0]) {
      difuse.endGame();
      difuse.cycling = false;
      difuse.wake(t);
      if (difuse.display() != TEXT || difuse.over != Difuse::PLAIN) difuse.pick(TEXT, t);
    } else if (difuse.display() == TEXT) difuse.show(CLOCK, t);
  }
  // Until someone opens the page for the first time, Difuse shows its address once it's on WiFi. After 10 minutes it gives up until the next start.
  if (WiFi.status() != WL_CONNECTED) onlineAt = 0;
  else if (!onlineAt) onlineAt = t;
  if (pageOpened && !met) { met = true; prefs.putInt("met", 1); }
  difuse.greeting = (!met && onlineAt && t < 600) || t < addressUntil;
  if (nameFor >= 0) {
    xSemaphoreTake(lock, portMAX_DELAY);
    difuse.orbs.rename(nameFor, newName);
    nameFor = -1;
    xSemaphoreGive(lock);
    saveAt = t + 1;
  }
  { time_t clock = time(nullptr); difuse.orbs.now = clock > 1700000000 ? clock : 0; }
  static double friendsAt = 0;  // friendships change all the time, so they're only saved now and then
  if (t > friendsAt || restarting) { friendsAt = t + 1800; if (difuse.orbs.keep(10)) saveAt = t; }
  if (restarting) difuse.endDemo(t);
  static double saveClockAt = 0;
  if (difuse.clocks.dirty && !saveClockAt) saveClockAt = t + 1;
  if (saveClockAt && (t > saveClockAt || restarting)) {
    difuse.clocks.save(t);
    prefs.putBytes("clock", &difuse.clocks.s, sizeof difuse.clocks.s);
    saveClockAt = 0;
  }
  static uint32_t sharedRev = 0;
  if (difuse.clocks.rev != sharedRev) { sharedRev = difuse.clocks.rev; shareClock(t); }
  if (saveAt && !difuse.demo && (t >= saveAt || restarting)) {  // the demo's settings aren't yours
    prefs.putInt("bright", lroundf(difuse.brightness * 100)); prefs.putInt("hue", difuse.hue); prefs.putInt("sat", difuse.saturation); prefs.putInt("warmth", difuse.warmth);
    prefs.putInt("border", difuse.border);
    prefs.putBytes("tune", difuse.tune, sizeof difuse.tune);
    prefs.putBytes("lava", &difuse.lava, sizeof difuse.lava);
    difuse.orbs.keep(1);
    prefs.putBytes("orbs", &difuse.orbs.set, sizeof difuse.orbs.set);
    saveAt = 0;
  }

  if (difuse.gameBest > savedBest) prefs.putInt("best", savedBest = difuse.gameBest);
  if (difuse.stackBest > savedStack) prefs.putInt("best2", savedStack = difuse.stackBest);
  if (difuse.blocksBest > savedBlocks) prefs.putInt("best3", savedBlocks = difuse.blocksBest);
  if (difuse.cupsBest > savedCups) prefs.putInt("best4", savedCups = difuse.cupsBest);

  updateNetworks(t, dt);

  // Keep this version once it has run for 20 seconds and is on WiFi, so it can always be updated again.
  // If it crashes or gets unplugged before that, the board starts the previous version.
  if (!proven && t > 20 && updatesReady) {
    esp_ota_mark_app_valid_cancel_rollback();
    proven = true;
    Serial.println("This version works. Keeping it.");
  }

  timeval now;
  gettimeofday(&now, nullptr);
  bool timeKnown = now.tv_sec > 1700000000;
  // The sky changes slowly, so work it out every 10 seconds
  static double lastSky = -100;
  bool moved = placeSent.exchange(false);
  if (moved) { prefs.putFloat("lat", latitude); prefs.putFloat("lon", longitude); }
  if (timeKnown && (moved || !difuse.skyKnown || t - lastSky > 10)) {
    lastSky = t;
    double utc = now.tv_sec, day = 86400;
    sun = sunTimes(utc, latitude, longitude);
    if (utc < sun.rise) {
      double before = sunTimes(utc - day, latitude, longitude).set;
      difuse.sunAt = 1 + (utc - before) / (sun.rise - before);
    } else if (utc > sun.set) {
      double after = sunTimes(utc + day, latitude, longitude).rise;
      difuse.sunAt = 1 + (utc - sun.set) / (after - sun.set);
      sun = sunTimes(utc + day, latitude, longitude);  // the page shows what's next
    } else difuse.sunAt = (utc - sun.rise) / (sun.set - sun.rise);
    difuse.sunAt = constrain(difuse.sunAt, 0.0f, 1.999f);
    difuse.moon = moonPhase(utc);
    difuse.south = latitude < 0;
    difuse.skyKnown = true;
  }

  float hour = -1, minute = -1;
  difuse.night = false;
  difuse.unixNow = timeKnown ? now.tv_sec + now.tv_usec / 1e6 : 0;
  if (timeKnown) {
    tm local;
    localtime_r(&now.tv_sec, &local);
    minute = (local.tm_min + (local.tm_sec + now.tv_usec / 1e6f) / 60) / 60;
    hour = (local.tm_hour % 12 + minute) / 12;
    int at = local.tm_hour * 60 + local.tm_min;
    difuse.hourNow = at / 60.0f;
    difuse.secondNow = std::min(59, local.tm_sec);  // 60 on a leap second
    difuse.secondPart = now.tv_usec / 1e6f;
    static double antsSavedAt = t;
    if (antsLeftAt) {
      uint32_t away = now.tv_sec > (time_t)antsLeftAt ? (uint32_t)now.tv_sec - antsLeftAt : 0;
      difuse.ants.digNow(std::min<uint32_t>(60, away / (uint32_t)Ants::DIG_EVERY));
      antsLeftAt = 0;
    }
    if (difuse.ants.changed && t - antsSavedAt > 1800) { saveAnts(); antsSavedAt = t; }
    bool newYear = local.tm_mon == 0 && local.tm_mday == 1 && at < 2;  // the first two minutes of the year
    if (!newYear) partyOver = false;
    if (newYear && !partyOver && !difuse.party) { difuse.endDemo(t); difuse.endGame(); }
    difuse.party = newYear && !partyOver;
    difuse.night = nightMode && (nightFrom <= nightTo ? at >= nightFrom && at < nightTo : at >= nightFrom || at < nightTo);
  }
  uint32_t heardPi = piHeard;
  difuse.piKnown = heardPi && millis() - heardPi < 20000;
  difuse.piLoad = piLoad / 100.0f;
  difuse.piTemp = piTemp;
  // The ambiance timer: the last minute dims slowly to black, then the light goes off. Choosing anything else ends it.
  if (fadeAt && (difuse.mode() == ASLEEP || (t < fadeAt && (difuse.mode() == STOPPING || difuse.cycling || !Difuse::ambient(difuse.display()))))) fadeAt = 0;
  if (fadeAt && t >= fadeAt && difuse.mode() == RUNNING) difuse.sleep(t);
  float dusk = fadeAt ? fmaxf(0, fminf(1, (float)(fadeAt - t) / 60)) : 1;
  difuse.dusk = fadeAt ? dusk * dusk : fminf(1, difuse.dusk + dt);
  difuse.render(t, hour, minute);
  Difuse::Heard h = difuse.heard();
  int parts[10] = {h.display, h.strikes, h.ago, h.near, h.flash, h.rain, h.fire, h.flies, h.dusk, h.outside};
  for (int i = 0; i < 10; i++) heardNow[i] = parts[i];
  gameNow[0] = difuse.game; gameNow[1] = difuse.arcade() ? difuse.score() : difuse.gameRound; gameNow[2] = difuse.arcade() ? difuse.arcadeOver() : difuse.gameGot; gameNow[3] = difuse.bestNow(); gameNow[4] = difuse.gamePart();

  xSemaphoreTake(lock, portMAX_DELAY);
  Frame& f = frames[made % KEPT];
  f.ms = (uint32_t)(t * 1000) + 1;
  static uint8_t picture[PIXELS * 3];
  if (updating()) drawUpdate(picture, updateDone / 1000.0f, t, updateBright());  // for the page
  else if (t < testUntil && !difuse.party) drawTest(picture); else memcpy(picture, difuse.out, sizeof picture);
  memcpy(f.pixels, picture, sizeof f.pixels);
  made++;
  xSemaphoreGive(lock);
  if (!updating()) panel.show(panelOn ? picture : nullptr);  // during one, onUpdateMoved does it
  static uint32_t counted = 0;
  static double countedAt = 0;
  if (t - countedAt >= 1) { boardFps = lround((made - counted) / (t - countedAt)); counted = made; countedAt = t; }
  if (t - lastStatus > (touchFeel ? 0.15 : 0.5)) { lastStatus = t; shareStatus(timeKnown); }

  // Built-in LED: soft blue once online, blinking blue while it looks for WiFi
  static int shown = -1;
  int blue = WiFi.status() == WL_CONNECTED ? 6 : fmod(t, 0.6) < 0.3 ? 20 : 0;
  if (blue != shown) {
    shown = blue;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    rgbLedWrite(BOARD_LED, 0, 0, blue);
#else
    neopixelWrite(BOARD_LED, 0, 0, blue);
#endif
  }

  // Held for 10 seconds. The pass through this loop after that has saved whatever was still waiting, so now it can go.
  // It's the same as pulling the plug, except that the panel keeps its power, so it's told to go dark first.
  static int passes = 0;
  if (restarting && ++passes > 1) {
    if (difuse.ants.changed) saveAnts();
    prefs.end();
    static const uint8_t DARK[PIXELS * 3] = {};
    for (int i = 0; i < 3; i++) { panel.show(DARK); delay(40); }
    WiFi.disconnect();
    delay(150);
    esp_restart();
  }

  double spent = seconds() - t;
  delay(spent < 0.032 ? (int)((0.033 - spent) * 1000) : 1);  // about 30 frames a second
}
