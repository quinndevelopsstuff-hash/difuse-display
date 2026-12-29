// Notices when nothing gets through any more, even though the board thinks all is well, and fixes it.
// It only looks when nobody has asked for anything in a while, so it never gets in the way of a page that works.
#pragma once
#include <atomic>
#include <ping/ping_sock.h>
#include <lwip/sockets.h>

#ifndef PAGE_PORT
#define PAGE_PORT 80
#endif

struct Health {
  enum Trouble { FINE, WIFI_STUCK, SERVER_STUCK, LOOP_STUCK, NO_MEMORY };
  static constexpr uint32_t QUIET = 15000, EVERY = 10000;  // ms
  std::atomic<uint32_t> servedAt{0};   // the last time anyone was answered
  std::atomic<int> pinged{0};          // 0 waiting, 1 the router answered, 2 it didn't
  // A check only counts once it has worked. Some routers never answer, for one, and then their silence means nothing.
  bool routerAnswers = false, serverAnswers = false, hadMemory = false;
  int noRouter = 0, noServer = 0, noMemory = 0;
  uint32_t lookedAt = 0, beat = 0, beatAt = 0;

  void joined() { routerAnswers = false; noRouter = 0; pinged = 0; }  // a new connection, so start over

  static void onPing(esp_ping_handle_t p, void* me) {
    uint32_t got = 0;
    esp_ping_get_profile(p, ESP_PING_PROF_REPLY, &got, sizeof got);
    ((Health*)me)->pinged = got ? 1 : 2;
    esp_ping_delete_session(p);
  }
  void ping(uint32_t router) {
    if (!router) return;
    esp_ping_config_t c = ESP_PING_DEFAULT_CONFIG();
    ip_addr_t to = {};
    ip_addr_set_ip4_u32(&to, router);
    c.target_addr = to; c.count = 2; c.interval_ms = 500; c.timeout_ms = 1500;
    esp_ping_callbacks_t on = {};
    on.on_ping_end = onPing; on.cb_args = this;
    esp_ping_handle_t p;
    if (esp_ping_new_session(&c, &on, &p) != ESP_OK) return;
    if (esp_ping_start(p) != ESP_OK) esp_ping_delete_session(p);
  }
  // Asks its own web server for something small, the way a phone would
  static bool askMyself() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return false;
    timeval wait = {4, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &wait, sizeof wait);
    sockaddr_in at = {};
    at.sin_family = AF_INET; at.sin_port = htons(PAGE_PORT); at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    static const char ask[] = "GET /heard HTTP/1.1\r\nHost: me\r\nConnection: close\r\n\r\n";
    char answer[16];
    bool ok = !connect(s, (sockaddr*)&at, sizeof at) && send(s, ask, sizeof ask - 1, 0) > 0 && recv(s, answer, sizeof answer, 0) > 0;
    close(s);
    return ok;
  }

  // Call this often. made counts up while the display runs.
  Trouble look(uint32_t now, bool online, uint32_t router, uint32_t made, uint32_t biggestBlock) {
    if (made != beat || !beatAt) { beat = made; beatAt = now; }
    if (now - beatAt > 20000) return LOOP_STUCK;
    if (now - lookedAt < EVERY) return FINE;
    lookedAt = now;
    if (biggestBlock > 12000) hadMemory = true;
    noMemory = hadMemory && biggestBlock < 2500 ? noMemory + 1 : 0;
    if (noMemory >= 3) return NO_MEMORY;
    if (!online || now - servedAt < QUIET) { noRouter = noServer = 0; pinged = 0; return FINE; }
    int answer = pinged.exchange(0);
    if (answer == 1) { routerAnswers = true; noRouter = 0; }
    if (answer == 2 && routerAnswers) noRouter++;
    if (noRouter >= 3) { noRouter = 0; return WIFI_STUCK; }
    ping(router);
    if (askMyself()) { serverAnswers = true; noServer = 0; } else if (serverAnswers) noServer++;
    return noServer >= 3 ? SERVER_STUCK : FINE;
  }
};
