// The touch spot on the back: a finger near the foil makes the reading go up a little. This turns that into taps.
#pragma once
#include <math.h>
#include <stdint.h>

class TouchSpot {
 public:
  enum Event { NOTHING, TAP, DOUBLE_TAP, HOLD, LONG_HOLD };
  static constexpr float LONG = 10;  // seconds
  int feel = 2;          // 1 needs a firm touch, 4 only the lightest
  bool pressed = false;
  bool justPressed = false;
  float strength = 0;    // how far up the reading is, where 1 is enough to count

  void restart() { started = -1; pressed = justPressed = false; taps = 0; strength = 0; over = 0; }

  float heldFor() const { return pressed ? (float)(last - pressedAt) : 0; }
  Event feed(uint32_t raw, double t) {
    float v = raw;
    justPressed = false;
    if (started < 0) { started = t; base = v; noise = 0; last = t; }
    float dt = fminf(0.2f, (float)(t - last));
    last = t;
    if (t - started < 1.5) {  // learn what untouched looks like
      base += (v - base) * fminf(1, dt * 6);
      noise += (fabsf(v - base) - noise) * fminf(1, dt * 4);
      return NOTHING;
    }
    static const float NEED[5] = {0, 0.035f, 0.018f, 0.009f, 0.0035f};
    float need = fmaxf(base * NEED[feel < 1 ? 1 : feel > 4 ? 4 : feel], noise * 6), up = v - base;
    strength = up / need;
    over = up > need * (pressed ? 0.55f : 1) ? over + 1 : 0;
    under = over ? 0 : under + 1;
    if (!pressed && over >= 2) { pressed = justPressed = true; pressedAt = t; held = longHeld = false; }
    else if (pressed && under >= 2) {
      pressed = false;
      if (!held) { taps++; tappedAt = t; }
    }
    if (!pressed) {  // follow slow changes, like the room warming up
      base += up * fminf(1, dt / (up < 0 ? 0.6f : 8));
      noise += (fminf(fabsf(up), need) - noise) * fminf(1, dt / 4);
    }
    if (pressed && !held && t - pressedAt > 0.9) { held = true; taps = 0; return HOLD; }
    if (pressed && !longHeld && t - pressedAt >= LONG) { longHeld = true; return LONG_HOLD; }
    if (pressed && t - pressedAt > 12) { restart(); return NOTHING; }  // nobody holds it that long, so something else changed
    if (taps && !pressed && t - tappedAt > 0.32) { Event e = taps > 1 ? DOUBLE_TAP : TAP; taps = 0; return e; }
    return NOTHING;
  }

 private:
  double started = -1, last = 0, pressedAt = 0, tappedAt = 0;
  float base = 0, noise = 0;
  int over = 0, under = 0, taps = 0;
  bool held = false, longHeld = false;
};
