// Works out the color of all 256 LEDs. No hardware in here, so it can be tested anywhere.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

constexpr int N = 16, PIXELS = N * N, SLOTS = 8;
constexpr float LED_AMP_LIMIT = 0.7f;       // 256 idle LEDs add up to 0.26 amps, so the panel stays under 1
constexpr float AMP_PER_CHANNEL = 0.016f;   // one color of one LED at full, the high end for WS2812B

enum Display { CLOCK, WIFI_MAP, ORB, LAVA, RAIN, DISPLAYS };
enum Mode { ASLEEP, BOOTING, RUNNING, STOPPING };

// What the cycle shows: every display once, in order, each on or off and with its own time.
struct Cycle {
  struct Step { uint8_t display; bool on; uint16_t seconds; } steps[DISPLAYS] = {
    {CLOCK, true, 60}, {WIFI_MAP, true, 15}, {ORB, true, 15}, {LAVA, true, 30}, {RAIN, true, 30}};

  // As text, like 0.1.60-1.1.15 for display.on.seconds
  void write(char* out, size_t size) const {
    size_t at = 0;
    for (auto& s : steps) at += snprintf(out + at, at < size ? size - at : 0, "%s%d.%d.%d", at ? "-" : "", s.display, s.on, s.seconds);
  }
  // Displays that the text leaves out, such as ones added by an update, go at the end, switched on.
  bool read(const char* text) {
    Cycle fresh, c;
    bool seen[DISPLAYS] = {};
    int count = 0, d, on, secs, used;
    while (count < DISPLAYS && sscanf(text, "%d.%d.%d%n", &d, &on, &secs, &used) == 3) {
      if (d < 0 || d >= DISPLAYS || seen[d] || secs < 5 || secs > 3600) return false;
      seen[d] = true;
      c.steps[count++] = {(uint8_t)d, on != 0, (uint16_t)secs};
      text += used;
      if (*text == '-') text++;
    }
    if (!count || *text) return false;
    for (auto& s : fresh.steps) if (!seen[s.display]) c.steps[count++] = s;
    *this = c;
    return true;
  }
  int find(int display) const { for (int i = 0; i < DISPLAYS; i++) if (steps[i].display == display) return i; return 0; }
  int after(int display) const {  // the next display that's on, or the same one if there's no other
    int at = find(display);
    for (int i = 1; i <= DISPLAYS; i++) { auto& s = steps[(at + i) % DISPLAYS]; if (s.on) return s.display; }
    return display;
  }
  int first() const { for (auto& s : steps) if (s.on) return s.display; return CLOCK; }
};

struct Net {            // one WiFi network, drawn as a blob
  bool used = false;
  float x = 7.5f, y = 7.5f;
  float strength = 0;   // 0 weak to 1 strong
  float energy = 0;     // flares when busy
};

inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float ease(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }
// Sine of a clock that runs for months: wrap as a double first, or it gets jerky.
inline float wave(double t, double speed, double phase = 0) { return sinf((float)fmod(t * speed + phase, 2 * M_PI)); }
inline float blob(float x, float y, float cx, float cy, float w) {
  float d = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (w * w);
  return d > 9 ? 0 : expf(-d);
}

class Reactor {
 public:
  Net nets[SLOTS];
  float traffic = 0;        // all WiFi traffic heard, 0 to 1
  float brightness = 0.7f;  // slider, 0 to 1
  float hue = 207, saturation = 100;  // the color, as Apple Home counts it; 207 is reactor blue
  bool followColor = false;           // lava and rain use the chosen color instead of their own
  Cycle cycle;
  bool cycling = true;
  float amps = 0;           // estimate for the LEDs
  uint8_t out[PIXELS * 3];  // red, green, blue, row by row from the top left

  Reactor() {
    memset(out, 0, sizeof out);
    for (int i = 0; i < PIXELS; i++) {
      float a = i % N - 7.5f, b = i / N - 7.5f;
      radius[i] = sqrtf(a * a + b * b);
      angle[i] = fmodf(atan2f(a, -b) / (2 * (float)M_PI) + 1, 1);  // 0 at the top, clockwise
    }
  }

  Mode mode() const { return mode_; }
  Display display() const { return current; }
  void wake(double t) { if (mode_ == ASLEEP || mode_ == STOPPING) { mode_ = BOOTING; since = t; } }
  void sleep(double t) { if (mode_ == BOOTING || mode_ == RUNNING) { from = level; mode_ = STOPPING; since = t; } }
  void toggle(double t) { mode_ == ASLEEP || mode_ == STOPPING ? wake(t) : sleep(t); }
  void show(Display d, double t) { current = d; shownAt = t; }
  void next(double t) { show((Display)cycle.after(current), t); }

  // hour and minute are 0 to 1 around the face, or below 0 before the time is known
  void render(double t, float hour, float minute) {
    float dt = last < 0 ? 0 : fminf(0.1f, (float)(t - last));
    last = t;
    step((float)(t - since), t);

    if (mode_ == RUNNING && cycling) {
      const Cycle::Step& now = cycle.steps[cycle.find(current)];
      if (!now.on || t - shownAt > now.seconds) next(t);
    }
    if (mode_ == BOOTING || mode_ == RUNNING)
      for (int d = 0; d < DISPLAYS; d++) {
        bool on = d == (mode_ == BOOTING ? CLOCK : current);
        fade[d] = clamp01(fade[d] + (on ? dt : -dt) / 1.1f);
      }

    memset(rgb, 0, sizeof rgb);
    pickColor();
    if (mode_ == ASLEEP) drawAsleep(t);
    else {
      if (fade[CLOCK] > 0) drawClock(t, hour, minute, fade[CLOCK]);
      if (fade[WIFI_MAP] > 0) drawWifi(t, fade[WIFI_MAP] * clamp01(level.core));
      if (fade[ORB] > 0) drawOrb(t, fade[ORB] * clamp01(level.core));
      if (fade[LAVA] > 0) drawLava(t, fade[LAVA] * clamp01(level.core));
      if (fade[RAIN] > 0) drawRain(dt, fade[RAIN] * clamp01(level.core));
    }
    finish();
  }

 private:
  struct Levels { float core = 0, outer = 0, ring = -1; };
  Mode mode_ = ASLEEP;
  Display current = CLOCK;
  Levels level, from;
  double since = 0, shownAt = 0, last = -1;
  float fade[DISPLAYS] = {1};
  float color[3] = {0, 0.55f, 1};
  float radius[PIXELS], angle[PIXELS], rgb[PIXELS][3];

  void step(float t, double now) {
    level.ring = -1;
    if (mode_ == ASLEEP) { level.core = level.outer = 0; return; }
    if (mode_ == STOPPING) {  // rings go first, then the core
      level.outer = from.outer * (1 - ease(t / 0.6f));
      level.core = from.core * (1 - ease((t - 0.6f) / 0.9f));
      if (t > 1.6f) mode_ = ASLEEP;
      return;
    }
    if (mode_ == BOOTING) {
      static const float FLICKER[][2] = {{0, 0}, {.05f, .5f}, {.13f, 0}, {.3f, .3f}, {.36f, .05f}, {.42f, .7f},
                                         {.52f, 0}, {.85f, .45f}, {.92f, .1f}, {1, .8f}, {1.08f, .15f}};
      if (t < 1.3f) { for (auto& f : FLICKER) if (t >= f[0]) level.core = f[1]; }
      else { level.core = 1 + 0.9f * expf(-(t - 1.3f) * 2.5f); level.ring = (t - 1.3f) * 9; }
      level.outer = ease((t - 2.0f) / 1.3f);
      if (t > 3.8f) { mode_ = RUNNING; show(cycling ? (Display)cycle.first() : current, now); }
      return;
    }
    level.core = level.outer = 1;
  }

  // Everything is drawn in reactor blue. This swaps the blue part for the chosen color and leaves the white part white.
  void pickColor() {
    for (int c = 0; c < 3; c++) {
      float full = clamp01(fabsf(fmodf(hue / 60 + (c == 0 ? 0 : c == 1 ? 4 : 2), 6) - 3) - 1);
      color[c] = 1 + (full - 1) * clamp01(saturation / 100);
    }
  }
  void add(int i, float r, float g, float b) {
    float white = fminf(r, fminf(g, b)), rest = fmaxf(r, fmaxf(g, b)) - white;
    for (int c = 0; c < 3; c++) rgb[i][c] += white + rest * color[c];
  }
  // The WiFi map's colors mean signal strength, so they stay as they are.
  void addPlain(int i, float r, float g, float b) { rgb[i][0] += r; rgb[i][1] += g; rgb[i][2] += b; }

  void drawAsleep(double t) {
    float v = 0.08f + 0.07f * wave(t, 1.4);
    for (int i = 0; i < PIXELS; i++) if (radius[i] < 1) add(i, 0, v * 0.35f, v);
  }

  void drawClock(double t, float hour, float minute, float f) {
    float core = level.core * (mode_ == RUNNING ? 0.86f + 0.14f * wave(t, 2.1) : 1);
    bool known = hour >= 0;
    float spin = (float)fmod(t * 0.5, 1);
    for (int i = 0; i < PIXELS; i++) {
      float r = radius[i], a = angle[i];
      float c = clamp01(2.7f - r) * core, hot = clamp01(1.9f - r) * core;
      float lit;  // outer ring: how much of the hour has gone, or a spinner until the time is known
      if (known) lit = clamp01((minute * level.outer - a) * 40 + 0.5f);
      else { float d = fmodf(spin - a + 1, 1); lit = d < 0.3f ? 1 - d / 0.3f : 0; }
      float outer = clamp01(1.2f - fabsf(r - 7)) * (lit * 0.85f + 0.07f) * clamp01(level.outer * 4);
      float spot = 0;
      if (known) {
        float d = fabsf(a - hour); d = fminf(d, 1 - d);
        spot = clamp01(1.15f - fabsf(r - 4.3f)) * expf(-(d * d) / 0.003f) * level.outer;
      }
      float ring = level.ring > 0 ? clamp01(1.3f - fabsf(r - level.ring)) * 0.7f * clamp01(1.4f - level.ring / 14) : 0;
      add(i, f * (c * .06f + hot * .5f + spot * .6f + outer * .12f + ring * .25f),
             f * (c * .5f + hot * .45f + spot * .9f + outer * .62f + ring * .65f),
             f * (c * .95f + hot * .1f + spot + outer + ring));
    }
  }

  void drawWifi(double t, float f) {
    float you = (0.35f + 0.5f * traffic) * f;
    for (int i = 0; i < PIXELS; i++) { float v = blob(i % N, i / N, 7.5f, 7.5f, 1) * you; addPlain(i, v, v, v); }
    for (int n = 0; n < SLOTS; n++) {
      const Net& k = nets[n];
      if (!k.used) continue;
      float glow = (0.17f + 0.04f * wave(t, 1.1, n * 1.7) + 0.8f * k.energy) * f, w = 1.05f + 0.9f * k.energy, h = 1 - k.strength;
      for (int i = 0; i < PIXELS; i++) {
        float v = blob(i % N, i / N, k.x, k.y, w) * glow;
        addPlain(i, v * h * .75f, v * k.strength * .9f, v * (.55f + h * .45f));
      }
    }
  }

  static void orbAt(double t, float& x, float& y) {
    x = 7.5f + 5.1f * wave(t, .83) + .7f * wave(t, 2.1);
    y = 7.5f + 5.1f * wave(t, .61, 1.3) + .7f * wave(t, 1.7, M_PI / 2);
  }

  void drawOrb(double t, float f) {
    constexpr int TAIL = 10;
    float x[TAIL], y[TAIL], beat = 1 + 0.28f * wave(t, 2.6);
    for (int k = 0; k < TAIL; k++) orbAt(t - k * 0.12, x[k], y[k]);
    for (int i = 0; i < PIXELS; i++) {
      float px = i % N, py = i / N, tail = 0;
      for (int k = 1; k < TAIL; k++) {
        float q = 1 - (float)k / TAIL;
        tail = fmaxf(tail, blob(px, py, x[k], y[k], 1.5f) * q * sqrtf(q) * 0.6f);
      }
      float o = blob(px, py, x[0], y[0], 1.7f * beat), hot = blob(px, py, x[0], y[0], beat);
      add(i, f * (hot * .6f + tail * .04f), f * (o * .55f + hot * .4f + tail * .3f), f * (o + tail));
    }
  }

  // Slow blobs that rise, sink and melt into each other
  void drawLava(double t, float f) {
    constexpr int BLOBS = 6;
    float x[BLOBS], y[BLOBS], size[BLOBS];
    for (int b = 0; b < BLOBS; b++) {
      x[b] = 7.5f + 4.2f * wave(t, 0.07 + b * 0.013, b * 2.4);
      float lift = wave(t, 0.16 + b * 0.027, b * 1.9);
      y[b] = 7.5f - 8.5f * lift * (1.35f - 0.35f * lift * lift);  // lingers at the top and bottom
      size[b] = 2.1f + 0.35f * (b % 3) + 0.25f * wave(t, 0.4, b);
    }
    static const float OWN[3][3] = {{.07f, 0, .11f}, {1, .13f, .02f}, {1, .5f, .06f}};  // liquid, wax, hot wax
    for (int i = 0; i < PIXELS; i++) {
      float px = i % N, py = i / N, field = 0;
      for (int b = 0; b < BLOBS; b++) {
        float dx = px - x[b], dy = (py - y[b]) * 0.85f;
        field += size[b] * size[b] / (dx * dx + dy * dy + 0.6f);
      }
      float wax = ease((field - 0.75f) / 0.6f), hot = ease((field - 1.6f) / 2.5f) * (0.35f + 0.65f * py / (N - 1));
      float c[3];
      for (int k = 0; k < 3; k++) {
        float back = followColor ? color[k] * 0.06f : OWN[0][k], mid = followColor ? color[k] * 0.75f : OWN[1][k];
        float top = followColor ? 0.45f + 0.55f * color[k] : OWN[2][k];
        c[k] = (back + (mid - back) * wax + (top - mid) * wax * hot) * f;
      }
      addPlain(i, c[0], c[1], c[2]);
    }
  }

  // Bright drops with fading tails, one per column at most
  struct Drop { float y = 0, speed = 0, tail = 0, wait = 0; } drops[N];
  uint32_t dice = 2463534242u;
  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }

  void drawRain(float dt, float f) {
    for (int x = 0; x < N; x++) {
      Drop& d = drops[x];
      if (d.speed == 0 || d.y - d.tail > N) {
        bool first = d.speed == 0;
        d.speed = 5 + 8 * roll(); d.tail = 5 + 6 * roll(); d.wait = roll() * (first ? 3.0f : 1.8f); d.y = -1;
      }
      if (d.wait > 0) { d.wait -= dt; continue; }
      d.y += d.speed * dt;
      for (int y = 0; y < N; y++) {
        float back = d.y - y;                      // how far this pixel is behind the drop
        if (back < -1 || back > d.tail) continue;
        float head = clamp01(1 - fabsf(back)), q = back > 0 ? 1 - back / d.tail : 0;
        float v = fmaxf(head, 0.7f * q * q), white = 0.55f * head;
        static const float GREEN[3] = {.03f, 1, .18f};
        const float* c = followColor ? color : GREEN;
        addPlain(y * N + x, f * (c[0] * v + white), f * (c[1] * v + white * (1 - c[1] * v)), f * (c[2] * v + white));
      }
    }
  }

  // Brightness, then the power limit, then whole numbers for the LEDs
  void finish() {
    float scale = brightness * brightness, sum = 0;
    for (auto& p : rgb) for (float& v : p) { v = clamp01(v) * scale; sum += v; }
    amps = sum * AMP_PER_CHANNEL;
    float cut = amps > LED_AMP_LIMIT ? LED_AMP_LIMIT / amps : 1;
    amps *= cut;
    for (int i = 0; i < PIXELS; i++) for (int c = 0; c < 3; c++) out[i * 3 + c] = (uint8_t)(rgb[i][c] * cut * 255 + (cut < 1 ? 0 : 0.5f));
  }
};
