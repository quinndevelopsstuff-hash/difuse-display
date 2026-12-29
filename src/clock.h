// Alarms, a stopwatch and timers. They run here, so closing the page doesn't stop them.
// Two clocks are involved: t counts seconds since the board started and never jumps, and unix is the real time in
// seconds since 1970, or 0 while it isn't known yet. Alarms go by unix, everything that's counting goes by t.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum Style { FLASH, PULSE, SUNRISE, LOOK, BURSTS, SWEEP, STYLES };
struct Ending {
  uint8_t style = PULSE, rgb[3] = {0, 0, 0}, lasts = 0;  // black means the color Difuse has. lasts: 0 is 10 seconds, 1 a minute, 2 until someone stops it
  bool fine() const { return style < STYLES && lasts < 3; }
};

struct Clocks {
  static constexpr int ALARMS = 8, TIMERS = 3, LAPS = 50, LETTERS = 49;
  static constexpr double SNOOZE = 540, DAWN = 600, SOON = 30, LATE = 600, TRY_DAWN = 10;  // seconds
  enum State : uint8_t { OFF, RUNNING_, PAUSED, DONE };
  // What's saved. A timer is saved with how much was left and when that was.
  struct Alarm { uint8_t used, on, hour, minute, days; Ending end; uint32_t due, snoozed; char name[LETTERS]; };  // days: bit 0 is Sunday, none is once
  struct Timer { uint8_t state; Ending end; uint32_t total, left, at; char name[LETTERS]; };                      // total and left in ms
  struct Watch { uint8_t running; uint32_t base, at; uint8_t laps; uint32_t lap[LAPS]; };
  struct Saved { uint32_t version = 1; Alarm alarm[ALARMS] = {}; Timer timer[TIMERS] = {}; Watch watch = {}; } s;

  enum Kind { QUIET, TIMER, ALARM, TRY };
  struct Ring { Kind kind = QUIET; int index = 0; bool strong = false; double from = 0, shine = 0, dawn = 0; Ending end; } ring;  // shine is the moment itself, dawn is where a sunrise starts
  uint32_t rev = 1;    // goes up with every change, so the page knows when to look
  bool dirty = false;  // something worth saving changed

  // ---- what others ask ----
  bool ringing() const { return ring.kind != QUIET; }
  bool early(double t) const { return ringing() && t < ring.shine; }  // still the sunrise before it
  const char* ringName() const { return ring.kind == TIMER ? s.timer[ring.index].name : ring.kind == ALARM ? s.alarm[ring.index].name : ""; }
  double timerLeft(int i, double t) const { return s.timer[i].state == RUNNING_ ? fmax(0, ends[i] - t) : s.timer[i].state == PAUSED ? s.timer[i].left / 1000.0 : 0; }
  int nextTimer(double t) const {  // the one that ends first. A paused one only when nothing runs
    int best = -1;
    for (int i = 0; i < TIMERS; i++) {
      if (s.timer[i].state != RUNNING_ && s.timer[i].state != PAUSED) continue;
      if (best < 0 || s.timer[i].state < s.timer[best].state || (s.timer[i].state == s.timer[best].state && timerLeft(i, t) < timerLeft(best, t))) best = i;
    }
    return best;
  }
  bool watchOn() const { return s.watch.running || s.watch.base; }
  double watched(double t) const { return s.watch.base / 1000.0 + (s.watch.running ? fmax(0, t - watchFrom) : 0); }

  // ---- timers and stopwatch ----
  int startTimer(int i, uint32_t ms, Ending end, const char* name, double t) {
    if (i < 0) for (i = 0; i < TIMERS && s.timer[i].state != OFF; i++) {}
    if (i >= TIMERS || ms < 1000) return -1;
    if (ring.kind == TIMER && ring.index == i) ring.kind = QUIET;
    if (end.style == SUNRISE) end.style = PULSE;  // that one starts before its time, which only makes sense for alarms
    Timer& k = s.timer[i];
    k = {}; k.state = RUNNING_; k.total = k.left = ms; k.end = end; copyName(k.name, name); k.at = stamp;
    ends[i] = t + ms / 1000.0;
    changed();
    return i;
  }
  void pauseTimer(int i, double t) {
    if (i < 0 || i >= TIMERS) return;
    Timer& k = s.timer[i];
    if (k.state == RUNNING_) { k.left = (uint32_t)(timerLeft(i, t) * 1000); k.state = PAUSED; }
    else if (k.state == PAUSED) { ends[i] = t + k.left / 1000.0; k.state = RUNNING_; }
    k.at = stamp;
    changed();
  }
  void cancelTimer(int i) {
    if (i < 0 || i >= TIMERS) return;
    if (ring.kind == TIMER && ring.index == i) ring.kind = QUIET;
    s.timer[i].state = OFF;
    changed();
  }
  // The page counts too, so it says how far it was. That way a slow connection doesn't cost time.
  void watchGo(bool run, uint32_t ms, double t) { s.watch.running = run; s.watch.base = ms; s.watch.at = stamp; watchFrom = t; changed(); }
  void watchLap(uint32_t ms) { if (s.watch.laps < LAPS) s.watch.lap[s.watch.laps++] = ms; changed(); }
  void watchReset() { s.watch = {}; changed(); }

  // ---- alarms ----
  int setAlarm(int i, int hour, int minute, int days, bool on, Ending end, const char* name) {
    if (i < 0) for (i = 0; i < ALARMS && s.alarm[i].used; i++) {}
    if (i >= ALARMS || hour < 0 || hour > 23 || minute < 0 || minute > 59) return -1;
    if (ring.kind == ALARM && ring.index == i) ring.kind = QUIET;
    Alarm& a = s.alarm[i];
    a = {}; a.used = 1; a.on = on; a.hour = hour; a.minute = minute; a.days = days & 127; a.end = end; copyName(a.name, name);
    a.due = on && stamp ? nextDue(a, stamp) : 0;
    changed();
    return i;
  }
  void turnAlarm(int i, bool on) {
    if (i < 0 || i >= ALARMS || !s.alarm[i].used) return;
    if (ring.kind == ALARM && ring.index == i) ring.kind = QUIET;
    Alarm& a = s.alarm[i];
    a.on = on; a.snoozed = 0; a.due = on && stamp ? nextDue(a, stamp) : 0;
    changed();
  }
  void dropAlarm(int i) {
    if (i < 0 || i >= ALARMS) return;
    if (ring.kind == ALARM && ring.index == i) ring.kind = QUIET;
    s.alarm[i] = {};
    changed();
  }
  static uint32_t nextDue(const Alarm& a, uint32_t after) {  // the next time it's that time, in local time, whatever daylight saving does
    time_t base = after;
    tm local;
    localtime_r(&base, &local);
    for (int d = 0; d < 9; d++) {
      tm at = local;
      at.tm_mday += d; at.tm_hour = a.hour; at.tm_min = a.minute; at.tm_sec = 0; at.tm_isdst = -1;
      time_t when = mktime(&at);
      if (when > (time_t)after && (!a.days || a.days >> at.tm_wday & 1)) return when;
    }
    return 0;
  }

  // ---- the end of one ----
  void stop(double t) {
    if (ring.kind == TIMER) s.timer[ring.index].state = OFF;
    if (ring.kind == ALARM && early(t)) used(ring.index);  // stopped during the sunrise, so it skips this one
    ring.kind = QUIET;
    changed();
  }
  void snooze(double t) {
    if (ring.kind != ALARM) { stop(t); return; }
    Alarm& a = s.alarm[ring.index];
    if (early(t)) used(ring.index);
    a.snoozed = stamp + (uint32_t)SNOOZE;
    ring.kind = QUIET;
    changed();
  }
  void tryOut(Ending end, bool alarm, double t) {
    if (ring.kind == TIMER || ring.kind == ALARM) return;  // a real one comes first
    ring = {TRY, 0, alarm, t, end.style == SUNRISE ? t + TRY_DAWN : t, t, end};
    rev++;
  }

  void step(double t, double unix_) {
    uint32_t u = unix_ > 0 ? (uint32_t)unix_ : 0;
    if (u) {
      if (!stamp) wakeUp(t, u);  // the time just became known
      else if (fabs((unix_ - lastUnix) - (t - lastT)) > 90) for (auto& a : s.alarm) if (a.used && a.on) a.due = nextDue(a, u);  // the clock was set to something else
      lastUnix = unix_; lastT = t;
    }
    stamp = u;
    for (int i = 0; i < TIMERS; i++) if (s.timer[i].state == RUNNING_ && t >= ends[i]) { s.timer[i].state = DONE; changed(); }
    if (u) for (int i = 0; i < ALARMS; i++) {
      Alarm& a = s.alarm[i];
      if (!a.used || (ring.kind == ALARM && ring.index == i)) continue;
      if (a.snoozed && u >= a.snoozed) {
        bool missed = u - a.snoozed > LATE;
        a.snoozed = 0; changed();
        if (!missed) { ring = {ALARM, i, true, t, a.end.style == SUNRISE ? t + SOON : t, t, a.end}; continue; }
      }
      if (!a.on || !a.due) continue;
      double lead = a.end.style == SUNRISE ? DAWN : 0, to = (double)a.due - unix_;
      if (to > lead) continue;
      if (-to > LATE) { used(i); continue; }  // it was off when this one was due
      if (ring.kind == ALARM && to > 0) continue;  // a sunrise waits while another alarm rings
      a.snoozed = 0;
      ring = {ALARM, i, true, t, t + fmax(0, to), t + to - lead, a.end};
      if (to <= 0) used(i);
      changed();
    }
    if (ring.kind == ALARM && s.alarm[ring.index].on && s.alarm[ring.index].due && u >= s.alarm[ring.index].due) used(ring.index);  // the sunrise is over, this is the moment
    if (ring.kind == QUIET || ring.kind == TRY) for (int i = 0; i < TIMERS; i++) if (s.timer[i].state == DONE) { ring = {TIMER, i, false, t, t, t, s.timer[i].end}; changed(); break; }
    if (ringing()) {
      double lasts = ring.kind == TRY ? (ring.end.style == SUNRISE ? 4 : 8) : ring.end.lasts == 0 ? 10 : ring.end.lasts == 1 ? 60 : 3600;
      if (t - ring.shine > lasts) stop(t);
    }
  }

  void save(double t) {  // brings what's counting up to date before it's written
    for (int i = 0; i < TIMERS; i++) if (s.timer[i].state == RUNNING_) { s.timer[i].left = (uint32_t)(timerLeft(i, t) * 1000); s.timer[i].at = stamp; }
    if (s.watch.running) { s.watch.base = (uint32_t)(watched(t) * 1000); s.watch.at = stamp; watchFrom = t; }
    dirty = false;
  }
  bool load(const Saved& from, double t) {
    if (from.version != 1 || from.watch.laps > LAPS) return false;
    for (auto& a : from.alarm) if (a.hour > 23 || a.minute > 59 || a.name[LETTERS - 1] || !a.end.fine()) return false;
    for (auto& k : from.timer) if (k.state > DONE || k.name[LETTERS - 1] || !k.end.fine()) return false;
    s = from;
    for (int i = 0; i < TIMERS; i++) { if (s.timer[i].state == DONE) s.timer[i].state = OFF; ends[i] = t + s.timer[i].left / 1000.0; }
    watchFrom = t; loaded = true;
    return true;
  }

  // Orders from the page, like T,-1,300000,1,0,0|Tea. Fields that don't fit are ignored.
  void order(const char* text, double t) {
    const char* bar = strchr(text, '|');
    const char* name = bar ? bar + 1 : "";
    long v[9] = {}; int n = 0;
    for (const char* p = strchr(text, ','); p && n < 9 && (!bar || p < bar); p = strchr(p + 1, ',')) v[n++] = atol(p + 1);
    auto end = [&](int at) { Ending e; if (n < at + 3) return e; e.style = v[at] < 0 || v[at] >= STYLES ? (uint8_t)PULSE : (uint8_t)v[at]; for (int k = 0; k < 3; k++) e.rgb[k] = v[at + 1] >> (16 - 8 * k); e.lasts = v[at + 2] < 0 || v[at + 2] > 2 ? 0 : v[at + 2]; return e; };
    switch (text[0]) {
      case 'A': if (n >= 8) setAlarm(v[0], v[1], v[2], v[3], v[4], end(5), name); break;
      case 'O': if (n >= 2) turnAlarm(v[0], v[1]); break;
      case 'X': if (n >= 1) dropAlarm(v[0]); break;
      case 'T': if (n >= 5 && v[1] > 0 && v[1] <= 86400000) startTimer(v[0], v[1], end(2), name, t); break;
      case 'P': if (n >= 1) pauseTimer(v[0], t); break;
      case 'C': if (n >= 1) cancelTimer(v[0]); break;
      case 'W': if (n >= 2) watchGo(v[0], v[1], t); break;
      case 'V': if (n >= 1) watchLap(v[0]); break;
      case 'Z': watchReset(); break;
      case 'R': if (ringing()) { if (n && v[0]) snooze(t); else stop(t); } break;
      case 'Y': if (n >= 4) tryOut(end(1), v[0], t); break;
    }
  }

 private:
  double ends[TIMERS] = {}, watchFrom = 0, lastUnix = 0, lastT = 0;
  uint32_t stamp = 0;  // the real time as of the last step
  bool loaded = false;
  void changed() { rev++; dirty = true; }
  static void copyName(char* to, const char* name) { memset(to, 0, LETTERS); strncpy(to, name, LETTERS - 1); }
  void used(int i) {  // on to its next day, or off if it was only for once
    Alarm& a = s.alarm[i];
    if (a.days) a.due = nextDue(a, stamp > a.due ? stamp : a.due); else { a.on = 0; a.due = 0; }
    changed();
  }
  void wakeUp(double t, uint32_t u) {  // what was counting went on counting while the power was off
    if (loaded) {
      for (int i = 0; i < TIMERS; i++) {
        Timer& k = s.timer[i];
        if (k.state != RUNNING_ || !k.at || u < k.at) continue;
        ends[i] = t + k.left / 1000.0 - (u - k.at);  // that includes the time it took to start
        if (t - ends[i] > LATE) k.state = OFF;
      }
      if (s.watch.running && s.watch.at && u > s.watch.at) { s.watch.base += (u - s.watch.at) * 1000; watchFrom = t; }
      loaded = false; rev++;
    }
    for (auto& a : s.alarm) if (a.used && a.on && (!a.due || (a.days && u > a.due + LATE))) a.due = nextDue(a, u);
  }
};
