// A fast lane for game buttons. The web server answers one request at a time, so a tap could wait behind a picture that's
// still on its way to a phone with weak WiFi. This one has its own port and task, and does nothing but take taps.
#pragma once
#include <lwip/sockets.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

#ifndef EXPRESS_PORT
#define EXPRESS_PORT 81
#endif

struct Express {
  static constexpr int GUESTS = 2;
  void (*onTap)(int value, uint32_t ms) = nullptr;   // what was pressed, and when by this board's clock, or 0 if unknown
  uint32_t (*clock)() = nullptr;
  int door = -1;
  struct Guest { int fd = -1; int have = 0; uint32_t seen = 0; char text[900]; } guests[GUESTS];

  bool open() {
    door = socket(AF_INET, SOCK_STREAM, 0);
    if (door < 0) return false;
    int on = 1;
    setsockopt(door, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    sockaddr_in at = {};
    at.sin_family = AF_INET; at.sin_port = htons(EXPRESS_PORT); at.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(door, (sockaddr*)&at, sizeof at) || listen(door, 2)) { close(door); door = -1; return false; }
    fcntl(door, F_SETFL, O_NONBLOCK);
    return true;
  }
  void leave(Guest& g) { if (g.fd >= 0) close(g.fd); g.fd = -1; g.have = 0; }
  void answer(Guest& g) {  // "POST /x?v=0&t=12345", or just "/x" to learn what time it is here
    char* end = strchr(g.text, '\r');
    if (end) *end = 0;
    const char* v = strstr(g.text, "?v=");
    const char* t = strstr(g.text, "&t=");
    if (!strncmp(g.text, "POST /x", 7) && v && onTap) onTap(atoi(v + 3), t ? strtoul(t + 3, nullptr, 10) : 0);
    char body[16], out[200];
    int size = snprintf(body, sizeof body, "%lu", (unsigned long)clock());
    int n = snprintf(out, sizeof out, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\nCache-Control: no-store\r\nContent-Length: %d\r\n\r\n%s", size, body);
    if (send(g.fd, out, n, MSG_DONTWAIT) != n) leave(g);  // never wait for a phone
  }
  void step(int waitMs) {
    if (door < 0) { if (!open()) return; }
    fd_set in;
    FD_ZERO(&in); FD_SET(door, &in);
    int top = door;
    for (auto& g : guests) if (g.fd >= 0) { FD_SET(g.fd, &in); if (g.fd > top) top = g.fd; }
    timeval wait = {waitMs / 1000, (waitMs % 1000) * 1000};
    if (select(top + 1, &in, nullptr, nullptr, &wait) <= 0) return;
    for (auto& g : guests) if (g.fd >= 0 && FD_ISSET(g.fd, &in)) {
      int n = recv(g.fd, g.text + g.have, sizeof g.text - 1 - g.have, MSG_DONTWAIT);
      if (n <= 0) { if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) leave(g); continue; }
      g.have += n; g.text[g.have] = 0; g.seen = clock();
      char* end;
      while (g.fd >= 0 && (end = strstr(g.text, "\r\n\r\n"))) {  // taps have no body, so the next one starts right after
        int used = end + 4 - g.text;
        char keep[sizeof g.text];
        int rest = g.have - used;
        memcpy(keep, g.text + used, rest + 1);
        answer(g);
        if (g.fd < 0) break;
        memcpy(g.text, keep, rest + 1); g.have = rest;
      }
      if (g.fd >= 0 && g.have >= (int)sizeof g.text - 1) leave(g);
    }
    if (FD_ISSET(door, &in)) {
      int fd = accept(door, nullptr, nullptr);
      if (fd < 0) return;
      int on = 1;
      setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
      fcntl(fd, F_SETFL, O_NONBLOCK);
      Guest* seat = nullptr;
      for (auto& g : guests) if (g.fd < 0) { seat = &g; break; }
      if (!seat) { seat = guests; for (auto& g : guests) if ((int32_t)(g.seen - seat->seen) < 0) seat = &g; leave(*seat); }  // the quietest one gives up its place
      seat->fd = fd; seat->have = 0; seat->text[0] = 0; seat->seen = clock();
    }
  }
};
