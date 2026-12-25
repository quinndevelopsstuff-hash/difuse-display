// Tiny reactor, version 0.8: a 16x16 desk light with eleven displays, a focus timer and night mode, on the LED panel, a local web page and in Apple Home.
// The panel starts switched off. The page draws the exact pixels it gets.
#include <Arduino.h>
#include <HomeSpan.h>
#include <SpanRollback.h>  // a WiFi update has to prove itself, or the board goes back to the last good one
#include <Preferences.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_server.h>
#include <esp_ota_ops.h>
#include <esp_wifi.h>
#include <lwip/sockets.h>
#include <sys/time.h>
#include <time.h>

#include "displays.h"
#include "files.h"
#include "page.h"
#include "panel.h"
#include "sky.h"
#include "secrets.h"  // WIFI_NAME, WIFI_PASSWORD and OTA_HASH
#ifndef OTA_HASH
#error "No update password yet. Run the one-time setup command first."
#endif

const char* VERSION_NAME = "0.8";

constexpr int HOME_PORT = 1201;  // Apple Home talks here, so the page can keep the usual port 80
constexpr int PANEL_PIN = 2;     // the hole marked 2, to the panel's DIN (green wire)
constexpr int BOARD_LED = 21;   // built-in color LED
const char* HOSTNAME = "reactor";                       // http://reactor.local
const char* TIME_ZONE = "CST6CDT,M3.2.0,M11.1.0";       // US Central, daylight saving included

Reactor reactor;
Panel panel;
bool panelFound = false, panelOn = false;
double testUntil = 0;           // the panel test runs until then
Preferences prefs;
// Night mode, in minutes after midnight
bool nightMode = false;
int nightFrom = 22 * 60, nightTo = 7 * 60;
// Where the reactor is, for sunrise and sunset. A rough guess until the page sets it.
std::atomic<float> latitude{40}, longitude{-90};
std::atomic<bool> placeSent{false};
SunTimes sun = {0, 0};
// Sent by fivepi every few seconds, see pi/
std::atomic<int> piLoad{0}, piTemp{0};
std::atomic<uint32_t> piHeard{0};
Cycle newCycle;                 // sent by the page, picked up by loop()
bool cycleSent = false;
SemaphoreHandle_t lock;         // guards what the web server reads
// The last 2 seconds of frames, so the page can fetch several at once and play them smoothly
struct Frame { uint32_t ms; uint8_t pixels[PIXELS * 3]; };
constexpr int KEPT = 60;
Frame frames[KEPT];
uint32_t made = 0;              // how many frames so far; the next one goes in made % KEPT
int boardFps = 0;
String sharedStatus = "{}";

double seconds() { return esp_timer_get_time() / 1e6; }

// ---------- commands from the page ----------
struct Command { char what; int value; };
QueueHandle_t commands;

// ---------- Apple Home ----------
// HomeSpan runs in its own task. Changes from Home go through the same queue as the page's buttons.
std::atomic<int> nowOn{1}, nowBright{70}, nowHue{207}, nowSat{100};  // what the reactor is really doing

struct HomeLight : Service::LightBulb {
  SpanCharacteristic *power, *level, *hue, *sat;
  uint32_t fromHome = 0, toHome = 0;

  HomeLight() : Service::LightBulb() {
    power = new Characteristic::On(true);
    level = new Characteristic::Brightness(nowBright.load());
    level->setRange(5, 100, 1);
    hue = new Characteristic::Hue(nowHue.load());
    sat = new Characteristic::Saturation(nowSat.load());
  }

  void tell(char what, int value) { Command c = {what, value}; xQueueSend(commands, &c, 0); }

  boolean update() override {  // someone used the Home app or Siri
    fromHome = millis();
    if (hue->updated()) tell('h', lroundf(hue->getNewVal<float>()));
    if (sat->updated()) tell('s', lroundf(sat->getNewVal<float>()));
    if (level->updated()) tell('b', level->getNewVal());
    if (power->updated()) tell('o', power->getNewVal());
    return true;
  }

  void loop() override {  // someone used the page, so tell Home
    if (millis() - fromHome < 1500 || millis() - toHome < 500) return;
    toHome = millis();
    if (power->getVal() != nowOn) power->setVal(nowOn.load());
    if (level->getVal() != nowBright) level->setVal(nowBright.load());
    if (lroundf(hue->getVal<float>()) != nowHue) hue->setVal((float)nowHue.load());
    if (lroundf(sat->getVal<float>()) != nowSat) sat->setVal((float)nowSat.load());
  }
};

// While an update comes in, the radio should do nothing else
std::atomic<uint32_t> updateStarted{0};
void onHomeStatus(HS_STATUS status) { if (status == HS_OTA_STARTED) updateStarted = millis() | 1; }
bool updating() { uint32_t at = updateStarted; return at && millis() - at < 120000; }

void startHome() {
  homeSpan.enableOTA(OTA_HASH);  // WiFi updates, with a password. The board only knows its hash.
  homeSpan.setStatusCallback(onHomeStatus);
  homeSpan.setSketchVersion(VERSION_NAME);
  homeSpan.setPortNum(HOME_PORT);
  homeSpan.setHostNameSuffix("");  // plain reactor.local
  homeSpan.setWifiCredentials(WIFI_NAME, WIFI_PASSWORD);  // HomeSpan joins the WiFi, and rejoins if it drops
  homeSpan.begin(Category::Lighting, "Tiny Reactor", HOSTNAME, "Tiny Reactor");
  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new HomeLight();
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
      if (reactor.nets[s].used && !memcmp(WiFi.BSSID(pick[k]), stations[s].id, 6)) { keep[s] = placed[k] = true; slotOf[k] = s; }
  for (int k = 0; k < picked; k++) {
    if (placed[k]) continue;
    int s = 0;
    while (keep[s]) s++;
    keep[s] = true; slotOf[k] = s;
    memcpy(stations[s].id, WiFi.BSSID(pick[k]), 6);
    reactor.nets[s] = Net();  // starts at the center and drifts out
    heard[s] = 0;
  }
  for (int s = 0; s < SLOTS; s++) { reactor.nets[s].used = keep[s]; if (!keep[s]) memset(stations[s].id, 0, 6); }
  for (int k = 0; k < picked; k++) {
    int s = slotOf[k], i = pick[k];
    Station& n = stations[s];
    n.name = WiFi.SSID(i); n.rssi = WiFi.RSSI(i); n.channel = WiFi.channel(i);
    float strength = clamp01((n.rssi + 90) / 55.0f);
    float away = 6.6f - 3.9f * strength, turn = (s * 3 % SLOTS + 0.35f) / SLOTS * 2 * (float)M_PI;
    reactor.nets[s].strength = strength;
    n.tx = 7.5f + away * sinf(turn); n.ty = 7.5f - away * cosf(turn);
  }
}

void updateNetworks(double t, float dt) {
  bool online = WiFi.status() == WL_CONNECTED;
  bool showing = reactor.mode() == RUNNING && reactor.display() == WIFI_MAP;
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
  reactor.traffic = fmaxf(reactor.traffic * expf(-dt * 3), all ? clamp01(0.15f + 0.12f * log2f(all)) : 0);
  for (int s = 0; s < SLOTS; s++) {
    Net& n = reactor.nets[s];
    uint32_t count = heard[s].exchange(0);
    n.energy = fmaxf(n.energy * expf(-dt * 3), count ? clamp01(0.25f + 0.15f * log2f(count)) : 0);
    if (n.used) { n.x += (stations[s].tx - n.x) * fminf(1, dt * 1.5f); n.y += (stations[s].ty - n.y) * fminf(1, dt * 1.5f); }
  }
}

// ---------- web server ----------
esp_err_t sendPage(httpd_req_t* r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, PAGE, HTTPD_RESP_USE_STRLEN);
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
  xSemaphoreTake(lock, portMAX_DELAY);
  String copy = sharedStatus;
  xSemaphoreGive(lock);
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, copy.c_str(), copy.length());
}
esp_err_t takeCommand(httpd_req_t* r) {  // POST /do?c=d&v=1
  char query[40], c[4], v[8];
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
  char query[160], v[150];
  Cycle c;
  if (httpd_req_get_url_query_str(r, query, sizeof query) != ESP_OK || httpd_query_key_value(query, "v", v, sizeof v) != ESP_OK || !c.read(v))
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "Bad cycle");
  xSemaphoreTake(lock, portMAX_DELAY);
  newCycle = c;
  cycleSent = true;
  xSemaphoreGive(lock);
  return httpd_resp_send(r, "ok", 2);
}
void startServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = 8192;
  config.max_uri_handlers = 16;
  config.lru_purge_enable = true;  // drop the oldest visitor instead of refusing a new one
  config.open_fn = onOpen;
  httpd_handle_t server = nullptr;
  if (httpd_start(&server, &config) != ESP_OK) { Serial.println("Web server failed to start"); return; }
  auto route = [&](const char* path, httpd_method_t method, esp_err_t (*handler)(httpd_req_t*)) {
    httpd_uri_t u = {};
    u.uri = path; u.method = method; u.handler = handler;
    httpd_register_uri_handler(server, &u);
  };
  route("/", HTTP_GET, sendPage);
  route("/icon.png", HTTP_GET, sendIcon);
  route("/font.woff2", HTTP_GET, sendFont);
  route("/manifest.json", HTTP_GET, sendManifest);
  route("/frames", HTTP_GET, sendFrames);
  route("/status", HTTP_GET, sendStatus);
  route("/do", HTTP_POST, takeCommand);
  route("/cycle", HTTP_POST, takeCycle);
  route("/pi", HTTP_POST, takePi);
  route("/place", HTTP_POST, takePlace);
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

bool proven = false;  // this version has run well enough to keep

void shareStatus(bool timeKnown) {
  String j = "{\"display\":" + String((int)reactor.display()) + ",\"mode\":" + String((int)reactor.mode());
  j += ",\"cycling\":" + String(reactor.cycling ? "true" : "false") + ",\"bright\":" + String((int)lroundf(reactor.brightness * 100));
  j += ",\"watts\":" + String((panelOn ? panel.amps + 0.2f : reactor.amps) * 5, 1) + ",\"time\":" + String(timeKnown ? "true" : "false");
  j += ",\"hue\":" + String((int)reactor.hue) + ",\"sat\":" + String((int)reactor.saturation);
  j += ",\"channel\":" + String(WiFi.channel()) + ",\"rssi\":" + String(WiFi.RSSI());
  j += ",\"version\":" + quoted(VERSION_NAME) + ",\"slot\":" + quoted(esp_ota_get_running_partition()->label);
  j += ",\"up\":" + String((int)seconds()) + ",\"proven\":" + String(proven ? "true" : "false");
  char cycle[150];
  reactor.cycle.write(cycle, sizeof cycle);
  j += ",\"cycle\":\"" + String(cycle) + "\",\"follow\":" + String(reactor.followColor ? "true" : "false");
  j += ",\"timer\":" + String((int)ceilf(reactor.timerLeft(seconds()))) + ",\"timerShown\":" + String(reactor.showingTimer() ? 1 : 0);
  j += ",\"night\":" + String(nightMode ? 1 : 0);
  j += ",\"nightNow\":" + String(reactor.night ? 1 : 0) + ",\"nightFrom\":" + String(nightFrom) + ",\"nightTo\":" + String(nightTo);
  j += ",\"nightBright\":" + String((int)lroundf(reactor.nightBrightness * 100));
  j += ",\"piKnown\":" + String(reactor.piKnown ? "true" : "false") + ",\"piLoad\":" + String(piLoad.load()) + ",\"piTemp\":" + String(piTemp.load());
  if (reactor.skyKnown) {
    double utc = time(nullptr);
    j += ",\"rise\":" + String((long)sun.rise) + ",\"set\":" + String((long)sun.set) + ",\"moon\":" + String(reactor.moon, 1);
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
    if (!reactor.nets[s].used) continue;
    if (!first) j += ",";
    first = false;
    j += "{\"name\":" + quoted(stations[s].name) + ",\"rssi\":" + String(stations[s].rssi) + ",\"ch\":" + String(stations[s].channel) + "}";
  }
  j += "]}";
  xSemaphoreTake(lock, portMAX_DELAY);
  sharedStatus = j;
  xSemaphoreGive(lock);
}

// ---------- WiFi connection ----------
void onWifi(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    Serial.println("\nConnected. Open http://" + String(HOSTNAME) + ".local  or  http://" + WiFi.localIP().toString());
  } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    int why = info.wifi_sta_disconnected.reason;
    Serial.print("Not connected, reason " + String(why));
    if (why == 201) Serial.print(": can't find that network. Check the name, and that it has 2.4 GHz (this board has no 5 GHz)");
    if (why == 2 || why == 15 || why == 202 || why == 204) Serial.print(": the password looks wrong");
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  lock = xSemaphoreCreateMutex();
  commands = xQueueCreate(16, sizeof(Command));
  prefs.begin("reactor");
  nowBright = prefs.getInt("bright", 70);
  nowHue = prefs.getInt("hue", 207);
  nowSat = prefs.getInt("sat", 100);
  reactor.brightness = nowBright / 100.0f;
  reactor.hue = nowHue;
  reactor.saturation = nowSat;
  latitude = prefs.getFloat("lat", latitude);
  longitude = prefs.getFloat("lon", longitude);
  nightMode = prefs.getInt("night", 0);
  nightFrom = prefs.getInt("nightFrom", nightFrom);
  nightTo = prefs.getInt("nightTo", nightTo);
  reactor.nightBrightness = prefs.getInt("nightBright", 20) / 100.0f;
  reactor.followColor = prefs.getInt("follow", 0);
  reactor.cycle.read(prefs.getString("cycle", "").c_str());  // keeps the usual cycle if nothing is saved

  WiFi.onEvent(onWifi);
  // Black pictures go out from the start, even with the panel switched off. That keeps stray signals from lighting
  // it, and it means a driver problem shows up while an update is still on trial.
  panel.layout = Layout::unpack(prefs.getInt("layout", Layout().pack()));
  panelOn = prefs.getInt("panelOn", 0);
  panelFound = panel.begin(PANEL_PIN);
  if (!panelFound) Serial.println("Could not start the LED panel driver");

  startHome();
  WiFi.setSleep(false);  // smoother page
  configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
  startServer();
  reactor.wake(seconds());
  homeSpan.autoPoll();
}

void loop() {
  static double last = seconds(), lastStatus = 0, saveAt = 0;
  double t = seconds();
  float dt = fminf(0.1f, (float)(t - last));
  last = t;

  Command c;
  while (xQueueReceive(commands, &c, 0) == pdTRUE) {
    if (c.what == 'd' && c.value >= 0 && c.value < DISPLAYS) { reactor.cycling = false; reactor.wake(t); reactor.pick((Display)c.value, t); }
    if (c.what == 'a') { reactor.cycling = true; reactor.wake(t); reactor.pick(reactor.display(), t); }
    if (c.what == 'p') reactor.toggle(t);
    if (c.what == 'b') { reactor.brightness = constrain(c.value, 5, 100) / 100.0f; saveAt = t + 2; }
    if (c.what == 'o') { if (c.value) reactor.wake(t); else reactor.sleep(t); }
    if (c.what == 'h' || c.what == 'k') { reactor.hue = constrain(c.value, 0, 360); saveAt = t + 2; }
    if (c.what == 's') { reactor.saturation = constrain(c.value, 0, 100); saveAt = t + 2; }
    if (c.what == 'P') { panelOn = c.value; prefs.putInt("panelOn", panelOn); }
    if (c.what == 'S') { if (c.value > 0) reactor.startTimer(constrain(c.value, 1, 180) * 60, t); else reactor.stopTimer(t); }
    if (c.what == 'N') { nightMode = c.value; prefs.putInt("night", nightMode); }
    if (c.what == 'U') { nightFrom = constrain(c.value, 0, 1439); prefs.putInt("nightFrom", nightFrom); }
    if (c.what == 'V') { nightTo = constrain(c.value, 0, 1439); prefs.putInt("nightTo", nightTo); }
    if (c.what == 'W') { int v = constrain(c.value, 10, 60); reactor.nightBrightness = v / 100.0f; prefs.putInt("nightBright", v); }
    if (c.what == 'F') { reactor.followColor = c.value; prefs.putInt("follow", reactor.followColor); }
    if (c.what == 'T') testUntil = c.value ? t + 600 : 0;
    if (c.what == 'L') { panel.layout = Layout::unpack(c.value); prefs.putInt("layout", panel.layout.pack()); }
    if (c.what == 'k') reactor.saturation = 100;  // the page's slider picks a full color
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  bool changed = cycleSent;
  if (changed) { reactor.cycle = newCycle; cycleSent = false; }
  xSemaphoreGive(lock);
  if (changed) {
    char text[150];
    reactor.cycle.write(text, sizeof text);
    prefs.putString("cycle", text);
  }
  nowOn = reactor.mode() == BOOTING || reactor.mode() == RUNNING;
  nowBright = lroundf(reactor.brightness * 100);
  nowHue = reactor.hue;
  nowSat = reactor.saturation;
  if (saveAt && t > saveAt) {
    prefs.putInt("bright", nowBright); prefs.putInt("hue", nowHue); prefs.putInt("sat", nowSat);
    saveAt = 0;
  }

  updateNetworks(t, dt);

  // Keep this version once it has run for 20 seconds and is on WiFi, so it can always be updated again.
  // If it crashes or gets unplugged before that, the board starts the previous version.
  if (!proven && t > 20 && WiFi.status() == WL_CONNECTED) {
    homeSpan.markSketchOK();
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
  if (timeKnown && (moved || !reactor.skyKnown || t - lastSky > 10)) {
    lastSky = t;
    double utc = now.tv_sec, day = 86400;
    sun = sunTimes(utc, latitude, longitude);
    if (utc < sun.rise) {
      double before = sunTimes(utc - day, latitude, longitude).set;
      reactor.sunAt = 1 + (utc - before) / (sun.rise - before);
    } else if (utc > sun.set) {
      double after = sunTimes(utc + day, latitude, longitude).rise;
      reactor.sunAt = 1 + (utc - sun.set) / (after - sun.set);
      sun = sunTimes(utc + day, latitude, longitude);  // the page shows what's next
    } else reactor.sunAt = (utc - sun.rise) / (sun.set - sun.rise);
    reactor.sunAt = constrain(reactor.sunAt, 0.0f, 1.999f);
    reactor.moon = moonPhase(utc);
    reactor.south = latitude < 0;
    reactor.skyKnown = true;
  }

  float hour = -1, minute = -1;
  reactor.night = false;
  if (timeKnown) {
    tm local;
    localtime_r(&now.tv_sec, &local);
    minute = (local.tm_min + (local.tm_sec + now.tv_usec / 1e6f) / 60) / 60;
    hour = (local.tm_hour % 12 + minute) / 12;
    int at = local.tm_hour * 60 + local.tm_min;
    reactor.night = nightMode && (nightFrom <= nightTo ? at >= nightFrom && at < nightTo : at >= nightFrom || at < nightTo);
  }
  uint32_t heardPi = piHeard;
  reactor.piKnown = heardPi && millis() - heardPi < 20000;
  reactor.piLoad = piLoad / 100.0f;
  reactor.piTemp = piTemp;
  reactor.render(t, hour, minute);

  xSemaphoreTake(lock, portMAX_DELAY);
  Frame& f = frames[made % KEPT];
  f.ms = (uint32_t)(t * 1000) + 1;
  static uint8_t picture[PIXELS * 3];
  if (t < testUntil) drawTest(picture); else memcpy(picture, reactor.out, sizeof picture);
  memcpy(f.pixels, picture, sizeof f.pixels);
  made++;
  xSemaphoreGive(lock);
  panel.show(panelOn && !updating() ? picture : nullptr);
  static uint32_t counted = 0;
  static double countedAt = 0;
  if (t - countedAt >= 1) { boardFps = lround((made - counted) / (t - countedAt)); counted = made; countedAt = t; }
  if (t - lastStatus > 0.5) { lastStatus = t; shareStatus(timeKnown); }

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

  double spent = seconds() - t;
  delay(spent < 0.032 ? (int)((0.033 - spent) * 1000) : 1);  // about 30 frames a second
}
