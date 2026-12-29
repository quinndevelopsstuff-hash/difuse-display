// Works out the color of all 256 LEDs. No hardware in here, so it can be tested anywhere.
#pragma once
#include <algorithm>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

constexpr int N = 16, PIXELS = N * N, SLOTS = 8;
constexpr float LED_AMP_LIMIT = 0.7f;       // 256 idle LEDs add up to 0.26 amps, so the panel stays under 1
constexpr float AMP_PER_CHANNEL = 0.016f;   // one color of one LED at full, the high end for WS2812B

// ORB is no display of its own any more. The eyes turn into it when they go exploring. It stays here so the other numbers don't change.
enum Display { CLOCK, WIFI_MAP, ORB, LAVA, RAIN, FIRE, RIPPLES, HEART, PI_CORE, SUN, MOON, DRAWING, EMBER, LIFE, BLACK_HOLE, NOVA, FIREWORKS, FIREFLIES, SAND, PHOTOS, TEXT, EYES, HYPERSPACE, AQUARIUM, ANT_FARM, CITY, SCUFFLE, FLOOD, LIGHTNING, CANDLE, ORBARIUM, TREE, SNOW, DISPLAYS };
// The Ambiance page's sliders, each 0 to 100. The page and the saved settings go by these numbers.
enum Tune { STORM_OFTEN, STORM_FLASH, STORM_RAIN, STORM_FAR, CANDLE_FLICKER, CANDLE_SIZE, CANDLE_GLOW, CANDLE_COUNT, FIRE_SIZE, FIRE_SPEED, FIRE_SPARKS, FLY_COUNT, FLY_PACE, FLY_SYNC,
  STORM_SHOW,    // 100 is a storm to look at, 0 is only the light it throws through a window
  STORM_RANDOM,  // which of the four storm sliders change by themselves, one bit each
  CANDLE_SHOW, FIRE_SHOW, CANDLE_RANDOM, FIRE_RANDOM, FLY_RANDOM,
  IGNORE_NIGHT,  // which room lights stay bright at night: 1 the storm, 2 the candle, 4 the fire
  AMBIANCE_GLOW,  // how bright those are at night, on the same scale as Brightness
  TUNES };
// The lava lamp, saved as it is, so only add to the end
struct LavaSetup {
  uint8_t rgb[3][3] = {{255, 33, 5}, {255, 128, 15}, {162, 0, 255}};  // wax, hot wax, liquid
  uint8_t blobs = 6, size = 50, speed = 50, heat = 50, glow = 50, drift = 0;  // drift: the colors slowly go around
  bool classic() const { return !memcmp(rgb, LavaSetup().rgb, sizeof rgb); }
  bool fine() const { return blobs >= 1 && blobs <= 9 && size <= 100 && speed <= 100 && heat <= 100 && glow <= 100 && drift <= 1; }
  void change(int slot, int v) {
    if (v < 0) return;
    if (v > 100) v = 100;
    if (slot == 0) blobs = v < 1 ? 1 : v > 9 ? 9 : v;
    if (slot == 1) size = v;
    if (slot == 2) speed = v;
    if (slot == 3) heat = v;
    if (slot == 4) glow = v;
    if (slot == 5) drift = v > 0;
  }
};
constexpr int MAX_PHOTOS = 6, MAX_TEXT = 60;
enum GameState { NO_GAME, GET_READY, WATCH, YOUR_TURN, RIGHT, GAME_OVER, PICTURE, STACKER, BLOCKS, CUPS };
enum EyeKind { ROBOT, ROUND, CAT, CYCLOPS, ANGRY, DROWSY, EYE_KINDS };
enum Act { NO_ACT, CHEER, DROOP, LOVE, STARRY, LAUGH, CRY, MAD, DIZZY, SHOCKED, WINK, ZZZ, COOL, PEEK, ASK, ACTS };  // short things the eyes do on top of whatever is showing
enum Mode { ASLEEP, BOOTING, RUNNING, STOPPING };

// What the cycle shows: every display once, in order, each on or off and with its own time.
struct Cycle {
  struct Step { uint8_t display; bool on; uint16_t seconds; } steps[DISPLAYS] = {
    {CLOCK, true, 60}, {WIFI_MAP, true, 15}, {ORB, false, 15}, {LAVA, true, 30}, {RAIN, true, 30},
    {FIRE, true, 30}, {RIPPLES, true, 30}, {HEART, true, 15}, {PI_CORE, true, 15}, {SUN, true, 15}, {MOON, true, 15}, {DRAWING, false, 30},
    {EMBER, true, 30}, {LIFE, true, 60}, {BLACK_HOLE, true, 30}, {NOVA, true, 30},
    {FIREWORKS, true, 30}, {FIREFLIES, true, 60}, {SAND, true, 60}, {PHOTOS, true, 60}, {TEXT, true, 30}, {EYES, true, 60}, {HYPERSPACE, true, 60}, {AQUARIUM, true, 60}, {ANT_FARM, true, 60}, {CITY, true, 60}, {SCUFFLE, true, 60}, {FLOOD, false, 60}, {LIGHTNING, false, 60}, {CANDLE, true, 60}, {ORBARIUM, true, 120}, {TREE, true, 60}, {SNOW, true, 60}};

  // As text, like 0.1.60-1.1.15 for display.on.seconds
  void write(char* out, size_t size) const {
    size_t at = 0;
    for (auto& s : steps) at += snprintf(out + at, at < size ? size - at : 0, "%s%d.%d.%d", at ? "-" : "", s.display, s.on, s.seconds);
  }
  // Displays that the text leaves out, such as ones added by an update, go at the end, on or off as listed above.
  bool read(const char* text) {
    Cycle fresh, c;
    bool seen[DISPLAYS] = {};
    int count = 0, d, on, secs, used;
    bool any = false;
    while (count < DISPLAYS && sscanf(text, "%d.%d.%d%n", &d, &on, &secs, &used) == 3) {
      if (d < 0 || d >= DISPLAYS || seen[d] || secs < 5 || secs > 3600) return false;
      seen[d] = true;
      c.steps[count++] = {(uint8_t)d, on && d != ORB, (uint16_t)secs};
      any |= on && d != ORB;
      text += used;
      if (*text == '-') text++;
    }
    if (!count || *text) return false;
    for (auto& s : fresh.steps) if (!seen[s.display]) c.steps[count++] = s;
    if (!any) c.steps[c.find(EYES)].on = true;  // it was only the orb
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

// The letters: 5 wide and 7 tall, from space to ~, one byte per column with the top row in the lowest bit
static const uint8_t LETTERS[95][5] = {
  {0,0,0,0,0},{0,0,0x5f,0,0},{0,7,0,7,0},{0x14,0x7f,0x14,0x7f,0x14},{0x24,0x2a,0x7f,0x2a,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},
  {0,0x1c,0x22,0x41,0},{0,0x41,0x22,0x1c,0},{0x14,8,0x3e,8,0x14},{8,8,0x3e,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0,0x40,0,0},{0x20,0x10,8,4,2},
  {0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},
  {0,0,0x24,0,0},{0,0x40,0x34,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3e},
  {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},
  {0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0xc,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
  {1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},
  {0,0x7f,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7f,0},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},{0,1,2,4,0},
  {0x20,0x54,0x54,0x54,0x78},{0x7f,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7f},{0x38,0x54,0x54,0x54,0x18},{4,0x7e,5,1,0},{0xc,0x52,0x52,0x52,0x3e},{0x7f,8,4,4,0x78},{0,0,0x7d,0,0},{0x20,0x40,0x44,0x3d,0},
  {0x7f,0x10,0x28,0x44,0},{0,0,0x7f,0,0},{0x7c,4,0x18,4,0x78},{0x7c,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7c,0x14,0x14,0x14,8},{8,0x14,0x14,0x18,0x7c},{0x7c,8,4,4,8},{0x48,0x54,0x54,0x54,0x20},
  {4,0x3f,0x44,0x40,0x20},{0x3c,0x40,0x40,0x20,0x7c},{0x1c,0x20,0x40,0x20,0x1c},{0x3c,0x40,0x30,0x40,0x3c},{0x44,0x28,0x10,0x28,0x44},{0xc,0x50,0x50,0x50,0x3c},{0x44,0x64,0x54,0x4c,0x44},
  {0,8,0x36,0x41,0},{0,0,0x7f,0,0},{0,0x41,0x36,8,0},{8,4,8,0x10,8}};

// A line of text as columns of lights, with one dark column between letters
struct Line {
  uint8_t column[MAX_TEXT * 6] = {};
  int columns = 0;
  void set(const char* text) {
    columns = 0;
    for (int n = 0; text[n] && n < MAX_TEXT; n++) {
      if (text[n] < ' ' || text[n] > '~') continue;
      const uint8_t* l = LETTERS[text[n] - ' '];
      int from = 0, to = 4;
      while (from < to && !l[from]) from++;
      while (to > from && !l[to]) to--;
      if (text[n] == ' ') to = from + 1;
      for (int i = from; i <= to; i++) column[columns++] = l[i];
      column[columns++] = 0;
    }
  }
};

struct Net {            // one WiFi network, drawn as a blob
  bool used = false;
  float x = 7.5f, y = 7.5f;
  float strength = 0;   // 0 weak to 1 strong
  float energy = 0;     // flares when busy
};

inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
inline float ease(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }

// What a cheek pushing up from below leaves of an eye
inline float cheekAt(float px, float py, float wide, float tall, float happy) {
  float r = 1.45f * wide;
  return clamp01(hypotf(px, py - tall - r + happy * (tall * 1.05f + 0.9f)) - r + 0.5f);
}
// How much of a robot eye covers a light px, py from its middle. Happy pushes a cheek up from below.
inline float eyeAt(float px, float py, float wide, float tall, float happy) {
  float round = fminf(wide, tall) * 0.9f, qx = fabsf(px) - wide + round, qy = fabsf(py) - tall + round;
  float v = clamp01(0.5f - (hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - round));
  return happy > 0.01f ? v * cheekAt(px, py, wide, tall, happy) : v;
}

// The updating screen: the eyes follow the end of a bar as it fills, then smile. done is 0 to 1.
// It keeps nothing between pictures, because the update draws it from its own task.
inline void drawUpdate(uint8_t* out, float done, double t, float bright) {
  float scale = 255 * bright * bright, happy = done >= 1 ? 1 : 0, look = happy ? 0 : done * 2 - 1;
  float b = fmodf((float)t, 3.4f), open = happy ? 1 : b < 0.1f ? 1 - b / 0.1f : ease((b - 0.12f) / 0.16f);
  for (int i = 0; i < PIXELS; i++) {
    float x = i % N, y = i / N, eyes = 0;
    for (int side = -1; side <= 1; side += 2) {
      float near = 1 + 0.12f * side * look, tall = fmaxf(0.55f, 3 * near * open);
      eyes += eyeAt(x - 7.5f - side * 3.6f - 1.3f * look, y - (happy ? 6.2f : 5.4f), 2.1f * near, tall, happy);
    }
    float bar = y == 12 || y == 13 ? (x >= 2 && x <= 13 ? 1 : 0) : 0, full = bar * clamp01(done * 12 - (x - 2));
    float white = 0.09f * eyes + 0.75f * full, blue = fmaxf(eyes, fmaxf(full, 0.13f * bar));
    out[i * 3] = clamp01(white) * scale;
    out[i * 3 + 1] = clamp01(fmaxf(white, blue * 0.59f)) * scale;
    out[i * 3 + 2] = clamp01(blue) * scale;
  }
}
// Sine of a clock that runs for months: wrap as a double first, or it gets jerky.
inline float wave(double t, double speed, double phase = 0) { return sinf((float)fmod(t * speed + phase, 2 * M_PI)); }
inline float blob(float x, float y, float cx, float cy, float w) {
  float d = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (w * w);
  return d > 9 ? 0 : expf(-d);
}

#include "arcade.h"
#include "worlds.h"
#include "tank.h"
#include "winter.h"
#include "demo.h"
#include "clock.h"

// What Ask Difuse can say. page.h has the same list. The first group means yes, then no, then who knows.
constexpr int YESES = 5, NOES = 5, ANSWERS = 13;
static const char* const ANSWER[ANSWERS] = {"YES", "YEP", "FOR SURE", "TOTALLY", "OH YEAH", "NO", "NAH", "NO WAY", "NOPE", "AS IF", "MAYBE", "WHO KNOWS", "TRY AGAIN"};

class Difuse {
 public:
  Net nets[SLOTS];
  float traffic = 0;        // all WiFi traffic heard, 0 to 1
  float brightness = 0.7f;  // slider, 0 to 1
  float hue = 207, saturation = 100;  // the color, as Apple Home counts it; 207 is Difuse blue
  // Night mode: while night is true, brightness eases down to nightBrightness
  bool night = false;
  float nightBrightness = 0.2f;
  int secondNow = 0;     // 0 to 59, for the digital clock's edge
  float secondPart = 0;  // and how far into it, 0 to 1
  enum { TICKING, SMOOTH, NO_SECONDS };
  int secondsLook = TICKING;
  bool compact = false;  // the hour is only a mark on the edge, and the minutes sit in the middle
  // The floodlight: one color, as bright as the power limit allows, day or night
  uint8_t flood[3] = {255, 255, 255};
  int warmth = 50;       // for white: 0 is cool, 100 is like a candle
  uint8_t tune[TUNES] = {50, 70, 40, 30, 35, 50, 50, 0, 50, 50, 0, 55, 50, 50, 100, 0, 100, 100, 0, 0, 0, 1, 50};
  float restartRing = 0;  // 0 to 1 while the touch spot is held to restart
  bool stormOutside() const { return tune[STORM_SHOW] < 50; }
  void strike() { strikeNow = true; }
  // What a phone needs to play along: how close and bright the last strike was, how long ago, and how strong the rest is
  struct Heard { int display, strikes, ago, near, flash, rain, fire, flies, dusk; bool outside; };
  Heard heard() {
    bool on = mode_ == RUNNING && ambient(current) && game == NO_GAME && !showingTimer() && !showingWatch() && !clocks.ringing() && !party;
    return {on ? (int)current : -1, strikes, (int)(fminf(strikeAge, 99) * 1000), (int)(strikeNear * 100), (int)(strikeFlash * 100), (int)(fmaxf(0, rainNow) * 100), (int)dial[FIRE_SIZE], (int)dial[FLY_COUNT], (int)(dusk * 100), stormOutside()};
  }
  static bool ambient(int d) { return d == LIGHTNING || d == CANDLE || d == FIRE || d == FIREFLIES; }
  float dusk = 1;        // goes to 0 as the ambiance timer runs out
  bool redTint = false;  // at night, whatever still makes sense in one color turns red
  // How hard the Raspberry Pi is working: load 0 to 1, temperature in Celsius
  bool piKnown = false;
  float piLoad = 0, piTemp = 50;
  // The sky. sunAt goes 0 to 1 from sunrise to sunset, then 1 to 2 from sunset to sunrise.
  bool skyKnown = false, south = false;
  float sunAt = 0, moon = 0;          // moon phase in degrees: 0 new, 180 full
  bool followColor = false;           // lava, rain, fire and ripples use the chosen color instead of their own
  LavaSetup lava;
  uint8_t drawing[PIXELS * 3] = {};   // what someone drew on the page, row by row from the top left
  bool drawn = false;                 // false while it is all black
  // Photos from the page, already shrunk to one color per LED. They take turns.
  uint8_t photos[MAX_PHOTOS][PIXELS * 3] = {};
  int photoCount = 0;
  void showPhoto(int i, double t) { photoAt = photoCount ? i % photoCount : 0; photoFrom = t; }
  // A message from the page, up to 60 letters, in its own color
  char text[MAX_TEXT + 1] = "";
  uint8_t textColor[3] = {0, 140, 255};
  void setText(const char* words) { strncpy(text, words, MAX_TEXT); text[MAX_TEXT] = 0; message.set(text); textScroll = 0; sizeText(); }
  EyeKind eyeKind = ROBOT;
  int border = 0;                     // around the eyes: 0 is none, -1 matches them, or a color like 0xff0000
  bool digital = false;               // the clock in numbers instead of rings
  bool focusEyes = true;              // the eyes keep you company during the focus timer
  void react(Act a, double t) { act = a; actAt = t; }
  int peeks = 2;                      // peek-a-boo: 0 is off, up to 3 for often
  void setPeeks(int v) { peeks = v; peekIn = nextPeek(); }
  bool reacting() const { return act != NO_ACT; }
  bool greeting = false;              // scrolls difuse.local, for someone who hasn't found the page yet
  Cycle cycle;
  bool cycling = true;
  float amps = 0;           // estimate for the LEDs
  uint8_t out[PIXELS * 3];  // red, green, blue, row by row from the top left

  Difuse() {
    memset(out, 0, sizeof out);
    address.set("difuse.local");
    for (int i = 0; i < PIXELS; i++) {
      float a = i % N - 7.5f, b = i / N - 7.5f;
      radius[i] = sqrtf(a * a + b * b);
      angle[i] = fmodf(atan2f(a, -b) / (2 * (float)M_PI) + 1, 1);  // 0 at the top, clockwise
    }
  }

  Mode mode() const { return mode_; }
  Display display() const { return current; }
  void wake(double t) { if (mode_ == ASLEEP || mode_ == STOPPING) { mode_ = BOOTING; since = t; } }
  void sleep(double t) { if (mode_ == BOOTING || mode_ == RUNNING) { from = level; mode_ = STOPPING; since = t; over = PLAIN; } }  // timers go on
  void toggle(double t) { mode_ == ASLEEP || mode_ == STOPPING ? wake(t) : sleep(t); }
  void show(Display d, double t) { current = d == ORB ? EYES : d; shownAt = t; }
  void pick(Display d, double t) { over = PLAIN; show(d, t); }  // someone chose it, so it covers the timer

  // Alarms, timers and the stopwatch. A timer's ring drains, and at the end it does what was chosen for it.
  Clocks clocks;
  double unixNow = 0;       // seconds since 1970, or 0 before that's known
  enum Over { PLAIN, ON_TIMER, ON_WATCH } over = PLAIN;  // shown instead of the display, until someone picks one
  void showOver(Over o, double t) { wake(t); over = o; }
  void stopTimer() { for (int i = 0; i < Clocks::TIMERS; i++) if (clocks.s.timer[i].state) clocks.cancelTimer(i); }
  bool showingTimer() const { return over == ON_TIMER && clocks.nextTimer(last) >= 0; }
  bool showingWatch() const { return over == ON_WATCH && clocks.watchOn(); }
  float timerLeft(double t) const { int n = clocks.nextTimer(t); return n < 0 ? 0 : (float)clocks.timerLeft(n, t); }

  void shuffle(uint32_t seed) { dice = seed | 1; }  // so it plays out differently after every start

  bool party = false;  // fireworks over everything, even while asleep

  // Color memory: it flashes a pattern on four pads, someone repeats it on the page, and it gets one longer each round
  GameState game = NO_GAME;
  int gameRound = 0, gameGot = 0, gameBest = 0;
  void startGame(double t) { bestBefore = gameBest; act = NO_ACT; gameRound = 0; gameGot = 0; setGame(GET_READY, t); pad = -1; }
  // The two that run here
  Stacker stacker;
  Blocks blocks;
  Cups cups;
  Ants ants;
  City city;
  Scuffle scuffle;
  Tree tree;
  Snow snow;
  Tank orbs;

  // The demo borrows the settings and gives them all back. Nothing it does gets saved.
  int demo = 0;  // 0 is off, 1 the short one, 2 the full one
  float demoLeft(double t) const { return demo ? fmaxf(0, DEMO_DARK + demoCues()[demoCount() - 1].at - (float)(t - demoFrom)) : 0; }
  bool demoWaits(double t) const { return demo && t - demoFrom < DEMO_DARK; }
  void startDemo(int which, double t) {
    endDemo(t);
    endGame();
    was = {mode_ == ASLEEP || mode_ == STOPPING, cycling, digital, over, (int)current, eyeKind, hue, saturation, {}};
    memcpy(was.tune, tune, sizeof tune);
    orbsWere = orbs;
    demo = which == 1 ? 1 : 2; demoFrom = t; cue = 0;
    cycling = digital = false; over = PLAIN;
    tune[STORM_SHOW] = tune[FIRE_SHOW] = 100; tune[STORM_RANDOM] = tune[FIRE_RANDOM] = 0; tune[STORM_RAIN] = 55; tune[STORM_FLASH] = 85; tune[STORM_FAR] = 15; tune[STORM_OFTEN] = 0;
    mode_ = ASLEEP; act = NO_ACT;
    memset(fade, 0, sizeof fade); fade[CLOCK] = 1; timerFade = watchFade = gameFade = actFade = greetFade = 0;
  }
  void endDemo(double t) {
    if (!demo) return;
    demo = 0; act = NO_ACT;
    cycling = was.cycling; digital = was.digital; over = was.over; eyeKind = was.kind; hue = was.hue; saturation = was.saturation;
    memcpy(tune, was.tune, sizeof tune);
    orbs = orbsWere;
    if (was.asleep) mode_ = ASLEEP;
    else { mode_ = RUNNING; since = t - 60; }
    show((Display)was.display, t);
  }
  float hourNow = -1;  // 0 to 24, or below 0 before the time is known
  // Where the sun is, or a guess from the clock until the location is worked out
  float sunNow() const { if (skyKnown) return sunAt; if (hourNow < 0) return 1.5f; float h = hourNow - 6.5f; if (h < 0) h += 24; return h < 12 ? h / 12 : h / 12; }
  int stackBest = 0, blocksBest = 0, cupsBest = 0;
  bool arcade() const { return game >= STACKER; }
  bool arcadeOver() const { return game == STACKER ? stacker.over : game == BLOCKS ? blocks.over : cups.over; }
  int score() const { return scoreOf(game); }
  int scoreOf(int g) const { return g == STACKER ? stacker.height : g == BLOCKS ? blocks.lines : cups.wins; }
  int& bestOf(int g) { return g == STACKER ? stackBest : g == BLOCKS ? blocksBest : cupsBest; }
  // What the page needs besides the score: whether it's time to pick a cup
  int gamePart() const { return game == CUPS ? cups.part == Cups::PICK : 0; }
  int bestNow() { return arcade() ? bestOf(game) : gameBest; }
  void startArcade(GameState which, double t) {
    act = NO_ACT; overAt = -1;
    roll();
    if (which == STACKER) stacker.start(); else if (which == BLOCKS) blocks.start(dice); else cups.start(dice);
    setGame(which, t);
    bestBefore = bestNow();
  }
  void playArcade(int move, float late = 0) { if (game == STACKER) stacker.tap(late); else if (game == BLOCKS) blocks.move(move); else if (game == CUPS) cups.pick(move); }
  void ask(int i, double t) { answered = i < 0 || i >= ANSWERS ? ANSWERS - 1 : i; answer.set(ANSWER[answered]); answerFits = fitBig(answer, bigAnswer); react(ASK, t); }
  void endGame() { game = NO_GAME; act = NO_ACT; }

  // The other games run on the phone, which sends a picture after every move and checks in every few seconds.
  // Half a minute without hearing from it ends the game.
  uint8_t picture[PIXELS * 3] = {};
  void showPicture(double t) { setGame(PICTURE, t); if (t - actAt > 0.7) act = NO_ACT; }  // the next move ends a reaction
  void stillPlaying(double t) { if (game == PICTURE) gameAt = t; }
  void press(int k, double t) {
    if (game != YOUR_TURN || k < 0 || k > 3) return;
    pad = k; padUntil = t + 0.25; gameAt = t;
    if (pattern[gameGot] != k) { setGame(GAME_OVER, t); return; }
    if (++gameGot < gameRound) return;
    if (gameRound > gameBest) gameBest = gameRound;
    setGame(RIGHT, t);
  }

  void next(double t) { show((Display)cycle.after(current), t); }

  // hour and minute are 0 to 1 around the face, or below 0 before the time is known
  void render(double t, float hour, float minute) {
    float dt = last < 0 ? 0 : fminf(0.1f, (float)(t - last));
    last = t;
    if (demo) stepDemo(t);
    step((float)(t - since), t);

    clocks.step(t, unixNow);
    bool timer = mode_ == RUNNING && showingTimer(), watch = mode_ == RUNNING && showingWatch(), timing = timer || watch;
    if (over != PLAIN && !timing && mode_ == RUNNING && !(over == ON_TIMER && clocks.ring.kind == Clocks::TIMER)) { over = PLAIN; shownAt = t; }  // it's over, so the display gets its full turn
    if (mode_ != STOPPING) { timerFade = clamp01(timerFade + (timer ? dt : -dt) / 0.8f); watchFade = clamp01(watchFade + (watch ? dt : -dt) / 0.8f); }
    nightMix = clamp01(nightMix + (night ? dt : -dt) / 4);
    redMix = clamp01(redMix + (night && redTint ? dt : -dt) / 4);

    if (mode_ == RUNNING && cycling && !timing) {
      const Cycle::Step& now = cycle.steps[cycle.find(current)];
      bool midway = current == TEXT && message.columns && textScroll > 1;  // let the message finish
      if (!now.on || (t - shownAt > now.seconds && !midway) || (current == TEXT && !message.columns) || (current == PI_CORE && !piKnown) || (current == DRAWING && !drawn) || (current == PHOTOS && !photoCount)) next(t);
    }
    if (mode_ == BOOTING || mode_ == RUNNING)
      for (int d = 0; d < DISPLAYS; d++) {
        bool on = d == (mode_ == BOOTING ? CLOCK : current) && !timing;
        fade[d] = clamp01(fade[d] + (on ? dt : -dt) / 1.1f);
      }

    memset(rgb, 0, sizeof rgb);
    memset(roomLight, 0, sizeof roomLight);
    roomLit = false;
    driftDials(dt);
    pickColor();
    if (mode_ == ASLEEP) { drawAsleep(t); redden(redMix); }
    else {
      if (fade[CLOCK] > 0) {
        bool numbers = digital && hourNow >= 0 && hour >= 0 && mode_ == RUNNING;  // waking up and waiting for the time still look like the ring
        numbersFade = clamp01(numbersFade + (numbers ? dt : -dt) / 0.6f);
        if (numbersFade < 1) drawClock(t, hour, minute, fade[CLOCK] * (1 - numbersFade));
        if (numbersFade > 0) drawDigital(dt, minute, fade[CLOCK] * numbersFade * clamp01(level.core));
      }
      if (fade[LAVA] > 0) drawLava(t, dt, fade[LAVA] * clamp01(level.core));
      if (fade[RAIN] > 0) drawRain(dt, fade[RAIN] * clamp01(level.core));
      if (fade[FIRE] > 0) drawFire(t, dt, fade[FIRE] * clamp01(level.core));
      if (fade[RIPPLES] > 0) drawRipples(dt, fade[RIPPLES] * clamp01(level.core));
      if (fade[HEART] > 0) drawHeart(t, fade[HEART] * clamp01(level.core));
      if (fade[MOON] > 0) drawMoon(t, fade[MOON] * clamp01(level.core));
      if (fade[EMBER] > 0) drawEmber(dt, fade[EMBER] * clamp01(level.core));
      if (fade[LIFE] > 0) drawLife(dt, fade[LIFE] * clamp01(level.core));
      if (fade[BLACK_HOLE] > 0) drawBlackHole(t, dt, fade[BLACK_HOLE] * clamp01(level.core));
      if (fade[FIREFLIES] > 0) drawFireflies(t, dt, fade[FIREFLIES] * clamp01(level.core)); else swarmAge = -1;
      if (fade[LIGHTNING] > 0) drawStorm(t, dt, fade[LIGHTNING] * clamp01(level.core)); else { strikeIn = 1.5f; strikeNow = false; }
      if (fade[CANDLE] > 0) drawCandle(t, dt, fade[CANDLE] * clamp01(level.core));
      if (fade[EYES] > 0) drawEyes(t, dt, fade[EYES] * clamp01(level.core)); else eyesAge = -1;
      drawBorder(dt, fade[EYES] * clamp01(level.core));
      if (fade[HYPERSPACE] > 0) drawHyperspace(dt, fade[HYPERSPACE] * clamp01(level.core)); else jumpAt = -1;
      if (fade[SNOW] > 0) snow.draw(rgb, fade[SNOW] * clamp01(level.core), t, dt); else snow.ready = false;
      if (fade[TEXT] <= 0) textScroll = 0;
      else if (textFits) drawBig(bigText, textColor, fade[TEXT] * clamp01(level.core));
      else drawLine(message, textScroll, dt, fade[TEXT] * clamp01(level.core), textColor);
      if (timerFade > 0) drawTimer(t, timerFade * clamp01(level.core));
      if (watchFade > 0) drawWatch(t, dt, watchFade * clamp01(level.core));
      redden(redMix);
      // From here on, displays that need their colors
      if (fade[WIFI_MAP] > 0) drawWifi(t, fade[WIFI_MAP] * clamp01(level.core));
      if (fade[PI_CORE] > 0) drawPi(t, dt, fade[PI_CORE] * clamp01(level.core));
      if (fade[SUN] > 0) drawSun(t, fade[SUN] * clamp01(level.core));
      if (fade[DRAWING] > 0) drawDrawing(fade[DRAWING] * clamp01(level.core));
      if (fade[PHOTOS] > 0) drawPhotos(t, dt, fade[PHOTOS] * clamp01(level.core)); else photoFrom = t;
      if (fade[NOVA] > 0) drawNova(t, dt, fade[NOVA] * clamp01(level.core)); else novaAge = -1;
      if (fade[AQUARIUM] > 0) drawAquarium(t, dt, fade[AQUARIUM] * clamp01(level.core)); else swimming = false;
      ants.step(dt);  // they never stop
      if (fade[ANT_FARM] > 0) ants.draw(rgb, fade[ANT_FARM] * clamp01(level.core), t);
      if (fade[CITY] > 0) { city.step(dt, hourNow < 0 ? 20 : hourNow); city.draw(rgb, fade[CITY] * clamp01(level.core), t, sunNow()); } else city.built = false;
      if (fade[SCUFFLE] > 0) { if (!scuffle.ready) { roll(); scuffle.dice = dice | 1; } scuffle.step(dt); scuffle.draw(rgb, fade[SCUFFLE] * clamp01(level.core), t); } else scuffle.ready = false;
      if (fade[TREE] > 0) tree.draw(rgb, fade[TREE] * clamp01(level.core), t, dt); else tree.age = -1;
      if (fade[ORBARIUM] > 0) { if (!orbs.ready) { roll(); orbs.dice = dice | 1; } orbs.hour = hourNow; orbs.step(dt, night); orbs.draw(rgb, fade[ORBARIUM] * clamp01(level.core), t); }
      if (fade[SAND] > 0) drawSand(t, dt, fade[SAND] * clamp01(level.core));
    }
    float bursts = mode_ == ASLEEP ? 0 : fade[FIREWORKS] * clamp01(level.core);
    // The address waits until Difuse is awake and has nothing better to do
    bool greets = greeting && !demo && mode_ == RUNNING && game == NO_GAME && !timing;
    if (greets && greetFade <= 0) scroll = 0;
    greetFade = clamp01(greetFade + (greets ? dt : -dt) / 0.8f);
    if (greetFade > 0) { cover(greetFade); bursts *= 1 - greetFade; drawLine(address, scroll, dt, greetFade, nullptr); }
    if (game != NO_GAME) stepGame(t, dt);
    gameFade = clamp01(gameFade + (game != NO_GAME ? dt : -dt) / 0.5f);
    if (gameFade > 0) { cover(gameFade); bursts *= 1 - gameFade; drawGame(t, gameFade); }
    // Now and then the eyes pop up over something else. Not over words, the timer or a game, and never at night.
    bool room = peeks && !demo && mode_ == RUNNING && current != EYES && current != TEXT && current != FLOOD && !(current == LIGHTNING && stormOutside()) && !(current == CANDLE && tune[CANDLE_SHOW] < 50) && !(current == FIRE && tune[FIRE_SHOW] < 50) && !timing && !night && !party && !greeting && game == NO_GAME && act == NO_ACT;
    if (room && (peekIn -= dt) <= 0) { react(PEEK, t); peekIn = nextPeek(); }
    if (act != NO_ACT && t - actAt > (act == CHEER ? 2.8 : act == DROOP ? 3.2 : act == PEEK ? 3.7 : act == ASK ? ASK_THINK + ASK_NOD + (answerFits ? 3.5 : (answer.columns + N) / ASK_PACE) : act == ZZZ ? 6 : 4.5)) act = NO_ACT;
    if (mode_ != RUNNING) act = NO_ACT;
    if (act != NO_ACT) acting = act;
    actFade = clamp01(actFade + (act != NO_ACT ? dt : -dt) / 0.3f);
    if (actFade > 0 && acting == PEEK) drawPeek(t, actFade);
    else if (actFade > 0) { cover(actFade); bursts *= 1 - actFade; drawAct(t, actFade); if (acting != ASK) drawBorder(0, fade[EYES] * actFade); redden(redMix * actFade); }
    partyFade = clamp01(partyFade + (party ? dt : -dt) / 1.5f);
    if (partyFade > 0) { cover(partyFade); bursts = fmaxf(bursts, partyFade); }
    float popping = drawRing(t, dt);
    bursts = fmaxf(bursts * (1 - ringFade), popping);
    if (bursts > 0) drawFireworks(dt, bursts);
    // Anything on top of the floodlight covers it, like the fireworks above
    if (restartRing > 0) for (int s = 0; s < EDGE; s++) {  // one LED at a time around the edge, brighter as it closes
      float v = clamp01(restartRing * EDGE - s) * (0.25f + 0.35f * restartRing);
      float* p = rgb[edgeSpot(s)];
      p[0] = fmaxf(p[0], v); p[1] = fmaxf(p[1], v * 0.55f); p[2] = fmaxf(p[2], v * 0.12f);
    }
    float beam = mode_ == ASLEEP ? 0 : fade[FLOOD] * clamp01(level.core) * (1 - greetFade) * (1 - gameFade) * (1 - partyFade) * (actFade > 0 && acting != PEEK ? 1 - actFade : 1);
    float open = mode_ == ASLEEP ? 0 : (1 - greetFade) * (1 - gameFade) * (1 - partyFade) * (actFade > 0 && acting != PEEK ? 1 - actFade : 1);
    finish(beam, open);
    if (demo && (t - demoFrom < DEMO_DARK || mode_ == ASLEEP)) memset(out, 0, sizeof out);  // really dark, for a clean cut
  }

 private:
  struct Was { bool asleep, cycling, digital; Over over; int display; EyeKind kind; float hue, saturation; uint8_t tune[TUNES]; } was = {};
  Tank orbsWere;
  double demoFrom = 0;
  int cue = 0;
  const Cue* demoCues() const { return demo == 1 ? DEMO_SHORT : DEMO_FULL; }
  int demoCount() const { return demo == 1 ? sizeof DEMO_SHORT / sizeof(Cue) : sizeof DEMO_FULL / sizeof(Cue); }
  void stepDemo(double t) {
    night = false; nightMix = redMix = 0; dusk = 1;  // for the camera
    while (demo && t - demoFrom >= DEMO_DARK + demoCues()[cue].at) {
      const Cue& c = demoCues()[cue++];
      switch (c.what) {
        case WAKE: current = CLOCK; wake(t); break;
        case SHOW:
          show((Display)c.a, t);
          if (c.a == ORBARIUM) orbs.perform();
          break;
        case SKIP_TO: if (current == NOVA) novaAge = c.a / 10.0f; if (current == HYPERSPACE) jumpAt = c.a / 10.0f; break;
        case BLINK: blinkAge = 0; blinkIn = 4; lookIn = 1.5f; goalX = goalY = 0; mood = CALM; moodIn = 9; break;
        case KIND: {  // changes while the eyes are shut
          static const struct { EyeKind kind; float hue; } OTHERS[3] = {{CAT, 42}, {CYCLOPS, 145}, {ROUND, 260}};
          int n = 0;
          eyeKind = was.kind; hue = was.hue; saturation = was.saturation;
          for (auto& o : OTHERS) if (o.kind != was.kind && n++ == c.a) { eyeKind = o.kind; hue = o.hue; saturation = 100; }
          tripKind = eyeKind;
          break;
        }
        case EXPLORE: if (trip == HOME) tripLeft = 0.91f; shortTrip = true; break;
        case CRUMB: orbs.treat(); break;
        case BALL: orbs.change(3, 1); break;
        case STRIKE: strike(); break;
        case REACT: react((Act)c.a, t); break;
        case SLEEP_NOW: from = level; mode_ = STOPPING; since = t; break;
        case THE_END: endDemo(t); break;
      }
    }
  }
  bool shortTrip = false;

  struct Levels { float core = 0, outer = 0, ring = -1; };
  Mode mode_ = ASLEEP;
  Display current = CLOCK;
  float numbersFade = 0;
  Levels level, from;
  double since = 0, shownAt = 0, last = -1;
  float fade[DISPLAYS] = {1}, timerFade = 0, nightMix = 0;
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

  // Everything is drawn in Difuse blue. This swaps the blue part for the chosen color and leaves the white part white.
  void pickColor() {
    for (int c = 0; c < 3; c++) {
      float full = clamp01(fabsf(fmodf(hue / 60 + (c == 0 ? 0 : c == 1 ? 4 : 2), 6) - 3) - 1);
      color[c] = 1 + (full - 1) * clamp01(saturation / 100);
    }
  }
  void add(int i, float r, float g, float b) {
    float white = fminf(r, fminf(g, b)), top = fmaxf(r, fmaxf(g, b));
    // A little white softens blue, but turns red pink. So colors without blue in them only keep what's meant to be white.
    if (white > 0) white *= color[2] + (1 - color[2]) * clamp01((white / top - 0.35f) / 0.4f);
    for (int c = 0; c < 3; c++) rgb[i][c] += white + (top - white) * color[c];
  }
  // The WiFi map's colors mean signal strength, so they stay as they are.
  void addPlain(int i, float r, float g, float b) { rgb[i][0] += r; rgb[i][1] += g; rgb[i][2] += b; }

  void drawAsleep(double t) {
    float v = 0.08f + 0.07f * wave(t, 1.4);
    for (int i = 0; i < PIXELS; i++) if (radius[i] < 1) add(i, 0, v * 0.35f, v);
  }

  // The clock in numbers: the hour on top in the chosen color, the minutes below in white. Digits melt into the next one.
  float ink[4][10] = {};  // how much of each digit shows, in each of the four places
  // The outer edge of the panel has 4 x 16 - 4 = 60 LEDs, since each corner sits on two sides: one for every second.
  // They go clockwise, and second 0 is at the top, just right of the middle.
  static constexpr int EDGE = 4 * N - 4;
  static_assert(EDGE == 60, "the seconds need exactly 60 LEDs around the edge");
  static int edgeSpot(int s) {
    constexpr int L = N - 1;
    int k = (s + N / 2) % EDGE;  // counted from the top left corner
    int x = k < L ? k : k < 2 * L ? L : k < 3 * L ? 3 * L - k : 0, y = k < L ? 0 : k < 2 * L ? k - L : k < 3 * L ? L : 4 * L - k;
    return y * N + x;
  }
  float tick[EDGE] = {}, tock[EDGE] = {};  // the trail, and the bright one in front
  void drawSeconds(float dt, float f, bool fresh) {
    int now = secondNow;
    for (int s = 0; s < EDGE; s++) {
      float on = s <= now, first = s == now;
      tick[s] = fresh ? on : tick[s] + (on - tick[s]) * clamp01(dt * (on ? 12 : 4));  // a full ring melts away at the new minute
      tock[s] = fresh ? first : tock[s] + (first - tock[s]) * clamp01(dt * (first ? 18 : 6));
      float v = f * (tick[s] * 0.2f + tock[s] * 0.4f);  // softer than the digits, so they stay easy to read
      add(edgeSpot(s), v * 0.09f, v * 0.5f, v);
    }
  }

  // The line around the edge, filling up like a status bar. at goes from 0 to 60. With 60 LEDs, one of them has to finish every
  // second, which looks like a tick however smoothly it fades. So the front is spread over 12 LEDs that all brighten together, at
  // a steady pace. Everything behind it is evenly lit. before is whether there was a minute before this one. Its full line
  // fades out while the new one starts.
  void drawSmooth(float at, bool before, float f) {
    constexpr float FRONT = 12;
    float reach = at * (EDGE + FRONT) / EDGE, old = before ? 1 - ease(at / 1.5f) : 0;  // the last LED is full right as the minute ends
    for (int s = 0; s < EDGE; s++) {
      float v = f * 0.26f * fmaxf(clamp01((reach - s) / FRONT), old);
      add(edgeSpot(s), v * 0.09f, v * 0.5f, v);
    }
  }

  // Compact: the minutes in the middle, one dark LED away from the edge, and the hour as a mark on the edge where an hour hand would point
  float compactFade = 0, compactInk[2][10] = {}, hourMark = -1;
  void drawCompact(int hour12, int minutes, float dt, float f, bool fresh) {
    static const char* const DIGIT[10][8] = {  // thin, or the holes in 0 and 8 would close up behind the diffuser
      {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}, {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}, {".###.", "#...#", "....#", "....#", "..##.", ".#...", "#....", "#####"},
      {".###.", "#...#", "....#", "..##.", "....#", "....#", "#...#", ".###."}, {"...#.", "..##.", ".#.#.", "#..#.", "#..#.", "#####", "...#.", "...#."}, {"#####", "#....", "#....", "####.", "....#", "....#", "#...#", ".###."},
      {".###.", "#...#", "#....", "####.", "#...#", "#...#", "#...#", ".###."}, {"#####", "....#", "....#", "...#.", "...#.", "..#..", "..#..", "..#.."}, {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", "#...#", ".###."},
      {".###.", "#...#", "#...#", "#...#", ".####", "....#", "#...#", ".###."}};
    for (int p = 0; p < 2; p++) for (int d = 0; d < 10; d++) {
      float& k = compactInk[p][d], to = d == (p ? minutes % 10 : minutes / 10);
      k = fresh ? to : k + (to - k) * clamp01(dt * 5);
      if (k < 0.01f) continue;
      for (int y = 0; y < 8; y++) for (int x = 0; x < 5; x++) if (DIGIT[d][y][x] == '#') { float v = f * k; addPlain((4 + y) * N + (p ? 9 : 2) + x, v * 0.92f, v * 0.83f, v * 0.68f); }
    }
    float to = hour12 % 12 * 5;
    if (fresh || hourMark < 0) hourMark = to;
    float away = fmodf(to - hourMark + EDGE * 1.5f, EDGE) - EDGE / 2;  // the short way around
    hourMark = fmodf(hourMark + away * clamp01(dt * 3) + EDGE, EDGE);
    bool warm = saturation > 40 && (hue < 65 || hue > 335);  // orange, unless the seconds are about that color already
    for (int s = 0; s < EDGE; s++) {
      float d = fabsf(fmodf(s - hourMark + EDGE * 1.5f, EDGE) - EDGE / 2), v = clamp01(1.9f - d);
      if (v > 0) {  // the mark covers the line below it
        float* c = rgb[edgeSpot(s)];
        for (int k = 0; k < 3; k++) c[k] *= 1 - v * f;
        v *= f * (d < 0.6f ? 0.95f : 0.6f);
        if (warm) addPlain(edgeSpot(s), v * 0.05f, v * 0.6f, v); else addPlain(edgeSpot(s), v, v * 0.38f, v * 0.02f);
      } else if (s % 5 == 0) add(edgeSpot(s), 0, f * 0.018f, f * 0.035f);  // faint dots at the other hours
    }
  }

  // Two numbers of up to two digits, one above the other
  void drawNumbers(int top, int low, float (*ink)[10], float dt, float f, bool fresh) {
    static const char* const DIGIT[10][6] = {{".####.", "##..##", "##..##", "##..##", "##..##", ".####."}, {"..##..", ".###..", "..##..", "..##..", "..##..", ".####."},
      {".####.", "##..##", "....##", "..###.", ".##...", "######"}, {"#####.", "....##", ".####.", "....##", "....##", "#####."}, {"##..##", "##..##", "##..##", "######", "....##", "....##"},
      {"######", "##....", "#####.", "....##", "....##", "#####."}, {".####.", "##....", "#####.", "##..##", "##..##", ".####."}, {"######", "....##", "...##.", "..##..", "..##..", "..##.."},
      {".####.", "##..##", ".####.", "##..##", "##..##", ".####."}, {".####.", "##..##", "##..##", ".#####", "....##", ".####."}};
    int want[4] = {top / 10 % 10, top % 10, low / 10, low % 10};
    for (int p = 0; p < 4; p++) for (int d = 0; d < 10; d++) {
      float to = d == want[p] && !(p == 0 && d == 0);  // no zero in front of the hour
      ink[p][d] = fresh ? to : ink[p][d] + (to - ink[p][d]) * clamp01(dt * 5);
      if (ink[p][d] < 0.01f) continue;
      int left = p < 2 && top < 10 ? 5 : p % 2 ? 9 : 1, up = p < 2 ? 1 : 9;
      for (int y = 0; y < 6; y++) for (int x = 0; x < 6; x++) if (DIGIT[d][y][x] == '#') {
        float v = f * ink[p][d];
        if (p < 2) add((up + y) * N + left + x, v * 0.09f, v * 0.09f, v);
        else addPlain((up + y) * N + left + x, v * 0.62f, v * 0.56f, v * 0.46f);
      }
    }
  }
  void drawDigital(float dt, float minute, float f) {
    int h = (int)hourNow % 12;
    bool fresh = fade[CLOCK] < 0.05f;
    if (secondsLook == SMOOTH) drawSmooth(secondNow + secondPart, true, f); else if (secondsLook == TICKING) drawSeconds(dt, f, fresh);
    int minutes = std::min(59, (int)(minute * 60));
    compactFade = fresh ? compact : clamp01(compactFade + (compact ? dt : -dt) / 0.6f);
    if (compactFade < 1) drawNumbers(h ? h : 12, minutes, ink, dt, f * (1 - compactFade), fresh);
    if (compactFade > 0) drawCompact(h, minutes, dt, f * compactFade, fresh);
  }

  // The stopwatch: minutes over seconds, or hours over minutes after an hour. The edge goes around once a minute.
  float watchFade = 0, watchInk[4][10] = {};
  void drawWatch(double t, float dt, float f) {
    double at = clocks.watched(t);
    int all = (int)at;
    bool fresh = watchFade < 0.05f, stopped = !clocks.s.watch.running;
    f *= stopped ? 0.75f + 0.25f * wave(t, 2.4) : 1;
    drawSmooth((float)fmod(at, 60), at >= 60, f);
    if (all < 3600) drawNumbers(all / 60, all % 60, watchInk, dt * 2, f, fresh); else drawNumbers(all / 3600 % 100, all / 60 % 60, watchInk, dt, f, fresh);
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

  // Slow blobs that rise, sink and melt into each other. Colors, shape and pace are up to whoever owns the lamp.
  static constexpr int MOST_BLOBS = 9;
  double lavaClock = 0;                    // runs faster or slower, so a new speed never makes the wax jump
  float waxed[3][3] = {}, waxShape[4] = {-1}, there[MOST_BLOBS] = {}, lavaTurn = 0;  // what shows now, on its way to what was chosen
  static void turnHue(float* c, float by) {  // by goes from 0 to 1 for once around
    float top = fmaxf(c[0], fmaxf(c[1], c[2])), low = fminf(c[0], fminf(c[1], c[2])), d = top - low;
    if (d < 0.004f) return;
    float h = top == c[0] ? (c[1] - c[2]) / d + 6 : top == c[1] ? (c[2] - c[0]) / d + 2 : (c[0] - c[1]) / d + 4;
    for (int k = 0; k < 3; k++) c[k] = low + d * clamp01(fabsf(fmodf(h + by * 6 + (k == 0 ? 0 : k == 1 ? 4 : 2), 6) - 3) - 1);
  }
  void drawLava(double t, float dt, float f) {
    const LavaSetup& l = lava;
    bool fresh = waxShape[0] < 0;
    float move = fresh ? 1 : clamp01(dt * 3), want[4] = {l.size / 100.0f, l.speed / 100.0f, l.heat / 100.0f, l.glow / 100.0f};
    if (fresh) { lavaClock = t; for (float& v : waxShape) v = 0; }
    for (int k = 0; k < 4; k++) waxShape[k] += (want[k] - waxShape[k]) * move;
    for (int b = 0; b < MOST_BLOBS; b++) there[b] = fresh ? b < l.blobs : clamp01(there[b] + (b < l.blobs ? dt : -dt) / 1.5f);
    lavaClock += dt * powf(3.2f, waxShape[1] * 2 - 1);
    lavaTurn = l.drift ? fmodf(lavaTurn + dt / 90, 1) : 0;
    bool follow = followColor && l.classic();  // a lamp with its own colors keeps them
    for (int w = 0; w < 3; w++) {  // wax, hot wax, liquid
      float c[3];
      for (int k = 0; k < 3; k++) c[k] = follow ? (w == 0 ? color[k] * 0.75f : w == 1 ? 0.45f + 0.55f * color[k] : color[k] * 0.55f) : l.rgb[w][k] / 255.0f;
      if (l.drift) turnHue(c, lavaTurn);
      if (w == 2) for (float& v : c) v *= 0.44f * waxShape[3] * waxShape[3];
      for (int k = 0; k < 3; k++) waxed[w][k] += (c[k] - waxed[w][k]) * move;
    }
    float x[MOST_BLOBS], y[MOST_BLOBS], size[MOST_BLOBS], big = 0.55f + 0.9f * waxShape[0];
    float all = 0;
    for (float v : there) all += v;
    big *= sqrtf(fminf(1, 8.5f / (all * big * big + 0.01f)));  // lots of big ones share the space, or the lamp would be full
    for (int b = 0; b < MOST_BLOBS; b++) {
      x[b] = 7.5f + 4.2f * wave(lavaClock, 0.07 + b * 0.013, b * 2.4);
      float lift = wave(lavaClock, 0.16 + b * 0.027, b * 1.9);
      y[b] = 7.5f - 8.5f * lift * (1.35f - 0.35f * lift * lift);  // lingers at the top and bottom
      size[b] = (2.1f + 0.35f * (b % 3) + 0.25f * wave(lavaClock, 0.4, b)) * big * ease(there[b]);
    }
    for (int i = 0; i < PIXELS; i++) {
      float px = i % N, py = i / N, field = 0;
      for (int b = 0; b < MOST_BLOBS; b++) {
        if (size[b] < 0.01f) continue;
        float dx = px - x[b], dy = (py - y[b]) * 0.85f;
        field += size[b] * size[b] / (dx * dx + dy * dy + 0.6f);
      }
      float wax = ease((field - 0.75f) / 0.6f), hot = fminf(1, ease((field - 1.6f) / 2.5f) * (0.35f + 0.65f * py / (N - 1)) * 2 * waxShape[2]), c[3];
      for (int k = 0; k < 3; k++) c[k] = (waxed[2][k] + (waxed[0][k] - waxed[2][k]) * wax + (waxed[1][k] - waxed[0][k]) * wax * hot) * f;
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

  // Smooth random hills between 0 and 1, for the flames
  static float hash(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
  }
  static float hills(float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float a = ease(x - ix), b = ease(y - iy);
    float top = hash(ix, iy) + (hash(ix + 1, iy) - hash(ix, iy)) * a;
    float low = hash(ix, iy + 1) + (hash(ix + 1, iy + 1) - hash(ix, iy + 1)) * a;
    return top + (low - top) * b;
  }

  void drawFire(double t, float dt, float f) {
    fireRise = fmodf(fireRise + dt * 2.6f * powf(3, dial[FIRE_SPEED] / 50.0f - 1), 4096);  // a third to three times the speed
    if (roomGlow(FIRE_SHOW, fireScene, dt, f)) {
      // From across the room: no flames, just their light wandering over the wall
      static const float GLOW[3] = {1, 0.26f, 0.005f};
      float whole = 0.72f + 0.56f * hills(fireRise * 0.8f, 71.5f) * (0.6f + 0.4f * hills(fireRise * 2.1f, 33.5f)), power = (0.15f + 0.8f * dial[FIRE_SIZE] / 100) * f * (1 - fireScene);
      for (int i = 0; i < PIXELS; i++) lightRoom(i, GLOW, power * whole * (0.45f + 1.1f * hills(i % N * 0.16f + 20, i / N * 0.16f + fireRise * 0.45f)), 4);
    }
    f *= fireScene;
    if (f <= 0) return;
    float rise = fireRise, squat = powf(1.9f, 1 - dial[FIRE_SIZE] / 50.0f), sway = wave(t, 0.7) * 0.8f;
    for (int i = 0; i < PIXELS; i++) {
      float x = i % N, up = N - 1 - i / N;  // height above the bottom
      float n = 0.65f * hills(x * 0.27f + sway * up * 0.06f, up * 0.22f - rise + 4096) +
                0.35f * hills(x * 0.6f + 40, up * 0.45f - rise * 1.7f + 8192);
      float middle = 1 - fabsf(x - 7.5f) / 11;
      float heat = clamp01((n * 1.5f + 0.35f) * middle - up * 0.075f * squat + (up < 2 ? 0.15f : 0));
      float red = ease(heat * 2.2f), gold = ease((heat - 0.35f) / 0.6f), tip = ease((heat - 0.8f) / 0.35f);
      if (followColor) add(i, f * tip * 0.5f, f * (red * 0.45f * 0.55f + tip * 0.4f), f * red * (0.45f + 0.55f * gold));
      else addPlain(i, f * red * (0.55f + 0.45f * gold), f * (gold * 0.36f + tip * 0.12f), f * tip * 0.05f);
    }
    // Sparks climb out of the flames, drifting and cooling
    if (dial[FIRE_SPARKS] > 1 && (sparkIn -= dt) <= 0) {
      sparkIn = (0.15f + roll()) * 60 / (dial[FIRE_SPARKS] + 8);
      for (auto& k : embers) if (k.life <= 0) { k = {4 + 8 * roll(), 13, 5 + 4 * roll(), 1, roll() * 6}; break; }
    }
    for (auto& k : embers) if (k.life > 0) {
      k.y -= k.speed * dt; k.life -= dt / 1.9f; k.x += dt * 1.6f * sinf(k.sway + k.y * 0.7f);
      float v = f * clamp01(k.life * 1.6f) * (0.6f + 0.4f * roll());
      if (k.y < 0) k.life = 0;
      else if (followColor) tintDot(k.x, k.y, v * 0.4f, v * 0.7f, v); else dot(k.x, k.y, v, v * 0.42f * k.life, v * 0.04f);
    }
  }
  float fireRise = 0, sparkIn = 1, fireScene = -1, candleScene = -1;
  struct FireSpark { float x, y, speed, life, sway; } embers[10] = {};

  // A candle or three. The flame breathes, leans and now and then ducks from a draft.
  float draftIn = 4, draftAge = 9, draftTo = 1, flameClock = 0;
  void drawCandle(double t, float dt, float f) {
    float wild = dial[CANDLE_FLICKER] / 100.0f, size = 0.62f + 0.76f * dial[CANDLE_SIZE] / 100.0f, warm = dial[CANDLE_GLOW] / 100.0f;
    int count = 1 + std::min(2, tune[CANDLE_COUNT] / 34);
    flameClock = fmodf(flameClock + dt * (0.8f + 3.2f * wild), 4096);
    draftAge += dt;
    if ((draftIn -= dt) <= 0) { draftAge = 0; draftTo = roll() < 0.5f ? -1 : 1; draftIn = (3 + 9 * roll()) / (0.35f + 1.6f * wild); }
    float draft = wild * draftAge * 5 * expf(1 - draftAge * 5 / 1.4f) / 1.4f;  // comes fast, settles slowly
    if (roomGlow(CANDLE_SHOW, candleScene, dt, f)) {
      static const float GLOW[3] = {1, 0.38f, 0.02f};  // the floodlight's candle, measured on this panel
      float n = 0.65f * hills(flameClock, 5.5f) + 0.35f * hills(flameClock * 2.3f, 9.5f), live = 1 + (0.10f + 0.95f * wild) * (n - 0.5f) - 0.5f * draft;
      float lean = 0.12f * (hills(flameClock * 0.7f, 2.5f) - 0.5f) + 0.3f * draft * draftTo, power = (0.12f + 0.68f * warm) * f * (1 - candleScene) * live;
      for (int i = 0; i < PIXELS; i++) lightRoom(i, GLOW, power * (1 + lean * (i % N - 7.5f) / 7.5f + 0.16f * (i / N - 7.5f) / 7.5f), 2);
    }
    f *= candleScene;
    if (f <= 0) return;
    static const float SPOT[3][3] = {{7.5f}, {4, 11}, {7.5f, 2.6f, 12.4f}}, TOP[3][3] = {{11.4f}, {11.6f, 9.8f}, {9.6f, 12, 11.2f}};
    if (count > 1) size *= count == 2 ? 0.86f : 0.74f;
    float glowing = 0;
    for (int k = 0; k < count; k++) {
      float x0 = SPOT[count - 1][k], top = TOP[count - 1][k], n = hills(flameClock + k * 37, 5.5f), n2 = hills(flameClock * 2.3f + k * 91, 9.5f);
      float live = 1 + (0.10f + 0.75f * wild) * (0.65f * n + 0.35f * n2 - 0.5f) - 0.45f * draft, tall = 7.4f * size * live, wide = 2.0f * sqrtf(size) * (1.08f - 0.10f * live);
      float lean = (0.25f + 2.6f * wild) * (hills(flameClock * 0.7f + k * 53, 2.5f) - 0.5f) + 2.6f * draft * draftTo, base = top - 0.6f, half = count == 1 ? 2.05f : 1.5f, w = 0;
      glowing += live / count;
      for (int i = 0; i < PIXELS; i++) {
        float x = i % N, y = i / N, h = (base - y) / tall, r = 0, g = 0, b = 0;
        // The halo in the air around it
        float dx = x - x0 - lean * 0.4f, dy = y - (base - tall * 0.45f), halo = warm * 0.17f * live * expf(-(dx * dx + dy * dy) / (26 * size * size + 8));
        r += halo; g += halo * 0.36f; b += halo * 0.035f;
        // The wax, lit from above
        if (y >= top - 0.5f) {
          float side = clamp01(half + 0.5f - fabsf(x - x0)), lit = side * (0.07f + 0.34f * live * expf(-(y - top) / 1.5f));
          r += lit; g += lit * 0.50f; b += lit * 0.17f;
        }
        // The flame: round at the bottom, a point at the top, darker by the wick
        if (h > -0.12f && h < 1.1f) {
          float up = clamp01(h);
          if (i % N == 0) w = wide * sqrtf(up + 0.10f) * powf(1 - up * 0.97f, 0.8f) * 1.75f;  // once a row is enough
          float d = fabsf(x - x0 - lean * up * up);
          float edge = clamp01(w - d + 0.35f) * clamp01((1.05f - h) * tall * 0.8f) * clamp01((h + 0.12f) * tall), core = clamp01((w * 0.62f - d) * 1.1f + 0.2f) * edge;
          float wick = 1 - 0.55f * expf(-(d * d) / 0.5f) * clamp01(1 - up * 5);
          r += edge * (0.75f + 0.25f * core) * wick; g += edge * (0.20f + 0.34f * core) * wick; b += edge * core * 0.10f * wick + 0.10f * edge * clamp01(1 - up * 6);
        }
        addPlain(i, f * r, f * g, f * b);
      }
    }
  }

  // Sliders set to random drift to somewhere new every minute or so. The storm has its own way, a surprise per strike.
  float dial[STORM_SHOW] = {}, dialGoal[STORM_SHOW] = {}, dialIn[STORM_SHOW] = {};
  void driftDials(float dt) {
    for (int k = CANDLE_FLICKER; k < STORM_SHOW; k++) {
      bool random = k < FIRE_SIZE ? tune[CANDLE_RANDOM] >> (k - CANDLE_FLICKER) & 1 : k < FLY_COUNT ? tune[FIRE_RANDOM] >> (k - FIRE_SIZE) & 1 : tune[FLY_RANDOM] >> (k - FLY_COUNT) & 1;
      if (!random) { dial[k] = tune[k]; dialIn[k] = 0; continue; }
      if ((dialIn[k] -= dt) <= 0) { dialGoal[k] = 100 * roll(); dialIn[k] = 40 + 50 * roll(); }
      dial[k] += (dialGoal[k] - dial[k]) * fminf(1, dt / 9);
    }
  }

  // Light for the room instead of something to look at. 1 is all that the power limit allows, spread over every LED.
  float roomLight[PIXELS][3] = {};
  bool roomLit = false;
  void lightRoom(int i, const float* c, float v, int which) {
    v *= LED_AMP_LIMIT / (AMP_PER_CHANNEL * PIXELS * (c[0] + c[1] + c[2]));
    float add[3] = {c[0] * v, c[1] * v, c[2] * v};
    roomLit = true;
    if (!(tune[IGNORE_NIGHT] & which)) {
      // 20% at night means 20% of the light. The usual curve would leave under one brightness step per LED, in dots.
      float dim = 1 + (fminf(1, nightBrightness / fmaxf(0.01f, brightness)) - 1) * nightMix, red = 0.4f * add[0] + 0.65f * add[1] + 0.4f * add[2];
      for (int k = 0; k < 3; k++) add[k] = dim * (add[k] + ((k ? 0 : red) - add[k]) * redMix);
    } else {
      // Ambiance brightness, for when the usual is too much and night mode too little. It goes by night mode's scale, so the
      // same number gives the same light on both. Above the usual brightness it goes by that slider's own curve.
      float want = fmaxf(0.05f, tune[AMBIANCE_GLOW] / 100.0f), usual = fmaxf(0.01f, brightness), share = want / usual;
      if (share > 1) share *= share;
      for (int k = 0; k < 3; k++) add[k] *= 1 + (share - 1) * nightMix;
    }
    for (int k = 0; k < 3; k++) roomLight[i][k] += add[k];
  }
  bool roomGlow(int show, float& scene, float dt, float f) {  // eases between the two when the switch flips
    float to = tune[show] < 50 ? 0 : 1;
    scene = scene < 0 || f < 0.05f ? to : scene + fmaxf(-dt, fminf(dt, to - scene));
    return scene < 1;
  }

  // A storm at night: clouds, rain, and lightning. Each strike flickers up to three times and the next one waits at
  // least 2 seconds, so there are never more than three flashes in any second, whatever the settings.
  static constexpr float STRIKE_REST = 2;
  float strikeIn = 1.5f, strikeAge = 99, strikeX = 8, strikeNear = 1, pulse[3] = {}, bolt[N] = {}, branch[N] = {}, rainClock = 0, cloudClock = 0;
  int branchFrom = 0;
  bool strikeNow = false;  // someone asked for one
  // A storm slider, or a new surprise if it's set to random
  float stormDial(int k) { return tune[STORM_RANDOM] >> k & 1 ? roll() : tune[k] / 100.0f; }
  float strikeFlash = 0.7f, rainNow = -1, rainGoal = 0, rainFor = 0, scene = -1;
  float windowSide = 1;
  int strikes = 0;
  void newStrike() {
    float far = stormDial(STORM_FAR);
    strikeFlash = stormDial(STORM_FLASH); windowSide = roll() < 0.5f ? -1 : 1;
    strikeNear = clamp01(1 - far + 0.5f * (roll() - 0.5f));
    strikes++;
    strikeAge = 0; strikeX = 2 + 12 * roll();
    pulse[0] = 1; pulse[1] = roll() < 0.75f ? 0.45f + 0.55f * roll() : 0; pulse[2] = pulse[1] > 0 && roll() < 0.45f ? 0.3f + 0.5f * roll() : 0;
    float x = strikeX, side = roll() < 0.5f ? -1 : 1, bx = 0;
    branchFrom = 4 + (int)(4 * roll());
    for (int y = 0; y < N; y++) {
      bolt[y] = x;
      if (y == branchFrom) bx = x;
      if (y > branchFrom) bx += side * (0.4f + 0.9f * roll());
      branch[y] = y >= branchFrom && y < branchFrom + 6 ? bx : -9;
      x = fminf(14.5f, fmaxf(0.5f, x + (roll() - 0.5f) * 3.1f - side * 0.15f));
    }
  }
  void drawStorm(double t, float dt, float f) {
    cloudClock = fmodf(cloudClock + dt * 0.22f, 4096);
    strikeAge += dt; strikeIn -= dt;
    if ((strikeIn <= 0 || strikeNow) && strikeAge > STRIKE_REST) {
      newStrike(); strikeNow = false;
      strikeIn = fmaxf(STRIKE_REST + 0.5f, 75 * powf(3.5f / 75, stormDial(STORM_OFTEN)) * (0.5f + roll()));  // about 75 seconds down to 3.5
    }
    float hot = 0;
    for (int k = 0; k < 3; k++) { float s = strikeAge - k * 0.17f; if (s >= 0) hot += pulse[k] * expf(-s * 17); }
    float to = stormOutside() ? 0 : 1;
    scene = scene < 0 || f < 0.05f ? to : scene + fmaxf(-dt, fminf(dt, to - scene));
    float after = strikeAge < 3 ? 0.22f * expf(-strikeAge * 3.2f) : 0, power = 0.12f + 0.88f * strikeFlash;
    float sky = fminf(1, hot + after) * power, seen = clamp01((strikeNear - 0.35f) * 4);  // far away, only the clouds light up
    if (tune[STORM_RANDOM] >> STORM_RAIN & 1) { if ((rainFor -= dt) <= 0) { rainFor = 25 + 50 * roll(); rainGoal = fmaxf(0, roll() * 1.2f - 0.2f); } }  // it comes and goes
    else { rainGoal = tune[STORM_RAIN] / 100.0f; rainFor = 0; }
    rainNow = rainNow < 0 ? rainGoal : rainNow + (rainGoal - rainNow) * fminf(1, dt / (rainFor > 0 ? 6 : 0.5f));
    // From outside: the closer the strike, the brighter and sharper. Far ones only glow, and take their time.
    float glow = 0, slow = 17 - 11 * (1 - strikeNear);
    for (int k = 0; k < 3; k++) { float s = strikeAge - k * 0.17f; if (s >= 0) glow += pulse[k] * expf(-s * slow) * clamp01(s * 12 + strikeNear * 1.3f); }
    glow = fminf(1, glow + after * 0.7f) * power * (0.22f + 0.78f * strikeNear);
    if (strikeAge < 3 && glow > 0.004f && scene < 1) {
      static const float SKY[3] = {0.80f, 1, 0.88f};  // 9000 K on this panel
      for (int i = 0; i < PIXELS; i++) lightRoom(i, SKY, f * (1 - scene) * glow * (1 + 0.45f * windowSide * (i % N - 7.5f) / 7.5f), 1);
    }
    f *= scene;
    if (f <= 0) return;
    for (int i = 0; i < PIXELS; i++) {
      float x = i % N, y = i / N, c = 0.6f * hills(x * 0.21f + cloudClock, y * 0.34f + 3) + 0.4f * hills(x * 0.5f - cloudClock * 1.6f + 60, y * 0.6f + 9);
      float cloud = c * clamp01(1.25f - y / 13), v = f * (0.012f + 0.075f * cloud);
      float dx = x - strikeX, dy = y - (seen > 0.5f ? 2 : 12), wide = seen > 0.5f ? 90 : 34, lit = expf(-(dx * dx + dy * dy * (seen > 0.5f ? 0.45f : 1.6f)) / wide);
      float s = f * sky * (0.25f + 0.75f * strikeNear) * lit * (seen > 0.5f ? 0.05f + 0.30f * c * c : 0.15f + 0.75f * c);
      addPlain(i, v * 0.16f + s * 0.66f, v * 0.34f + s * 0.76f, v + s);
    }
    if (rainNow > 0.01f) {
      float wet = rainNow, drops = 22 * wet;
      rainClock = fmodf(rainClock + dt * (0.75f + 0.5f * wet), 4096);
      for (int n = 0; n < drops; n++) {
        float at = rainClock * (0.85f + 0.3f * hash(n, 7)) + hash(n, 3) * 9, fall = at - floorf(at), v = f * fminf(1, drops - n) * (0.05f + 0.07f * hash(n, 5) + 0.10f * sky);
        float x = hash(n, (int)floorf(at) + 11) * 19 - 1 - 3.0f * fall, y = -2 + 19 * fall;
        for (int k = 0; k < 4; k++) { float w = v * (0.85f - 0.2f * k); dot(x + 0.16f * k, y - k, w * 0.45f, w * 0.7f, w); }  // a streak, not a dot
      }
    }
    if (seen > 0 && hot > 0.02f) {
      float v = f * fminf(1, hot * 1.15f) * seen * (0.3f + 0.7f * power);
      for (int y = 0; y < N; y++) {
        float next = y + 1 < N ? bolt[y + 1] : bolt[y];
        for (int k = 0; k < 3; k++) { float x = bolt[y] + (next - bolt[y]) * k / 3; dot(x, y + k / 3.0f, v * 0.62f, v * 0.66f, v * 0.8f); }
        if (branch[y] > -1 && branch[y] < 16) dot(branch[y], y, v * 0.28f, v * 0.32f, v * 0.45f);
      }
    }
  }

  // Drops land on dark water and their rings cross
  struct Ripple { float x = 0, y = 0, age = -1; } ripples[5];
  float untilDrop = 0;

  void drawRipples(float dt, float f) {
    untilDrop -= dt;
    for (auto& p : ripples) {
      if (p.age >= 0) { p.age += dt; if (p.age > 4.5f) p.age = -1; }
      else if (untilDrop <= 0) { p.x = 1 + 13 * roll(); p.y = 1 + 13 * roll(); p.age = 0; untilDrop = 0.7f + 1.5f * roll(); }
    }
    for (int i = 0; i < PIXELS; i++) {
      float light = 0, splash = 0;
      for (auto& p : ripples) {
        if (p.age < 0) continue;
        float d = hypotf(i % N - p.x, i / N - p.y), ring = p.age * 3.4f, dim = 1 - p.age / 4.5f;
        float w = (d - ring) / 1.05f, inner = (d - ring + 3.6f) / 1.1f;
        light += dim * dim * (expf(-w * w) + 0.35f * expf(-inner * inner) * clamp01(p.age));
        if (p.age < 0.5f) splash += (1 - p.age * 2) * expf(-d * d / 1.6f);
      }
      light = fminf(1, light); splash = fminf(1, splash);
      if (followColor) add(i, f * splash * 0.8f, f * (0.02f + light * 0.45f + splash * 0.8f), f * (0.05f + light * 0.85f + splash));
      else addPlain(i, f * (light * light * 0.12f + splash * 0.7f), f * (0.012f + light * 0.55f + splash * 0.9f), f * (0.06f + light * 0.8f + splash));
    }
  }

  // Two beats and a rest, 60 a minute
  void drawHeart(double t, float f) {
    float p = (float)fmod(t, 1.0);
    auto beat = [](float s) { return s < 0 ? 0 : s < 0.07f ? s / 0.07f : expf(-(s - 0.07f) * 8); };
    float thump = fmaxf(beat(p), 0.65f * beat(p - 0.27f)), size = 2.2f + 2.6f * thump, ring = p * 13;
    for (int i = 0; i < PIXELS; i++) {
      float d = radius[i];
      float body = expf(-(d * d) / (size * size)) * (0.22f + 0.78f * thump), hot = expf(-(d * d) / 3) * thump * 0.6f;
      float w = (d - ring) / 1.2f, out = expf(-w * w) * 0.35f * clamp01(1 - p * 1.5f);
      add(i, f * hot, f * (body * 0.55f + out * 0.55f + hot), f * (body + out + hot));
    }
  }

  // The Pi's core: spins faster with load, and goes from blue to red as it heats up
  float spin = 0, load = 0, warm = 0;

  void drawPi(double t, float dt, float f) {
    load += ((piKnown ? piLoad : 0) - load) * fminf(1, dt * 1.5f);
    warm += ((piKnown ? clamp01((piTemp - 45) / 35) : 0) - warm) * fminf(1, dt);
    spin = fmodf(spin + dt * (0.06f + 1.3f * load), 1);
    static const float HEAT[4][3] = {{0, .5f, 1}, {.45f, .2f, 1}, {1, .3f, .05f}, {1, .05f, .02f}};
    float at = warm * 2.999f, mix = at - (int)at, c[3];
    for (int k = 0; k < 3; k++) c[k] = (HEAT[(int)at][k] * (1 - mix) + HEAT[(int)at + 1][k] * mix) * (piKnown ? 1 : 0.25f);
    float pulse = 0.8f + 0.2f * wave(t, 2.1), size = 2.3f + 1.2f * load;
    for (int i = 0; i < PIXELS; i++) {
      float d = radius[i], turn = fmodf((angle[i] - spin + 1) * 3, 1);           // three blades
      float blade = clamp01(1.5f - fabsf(d - 5.8f)) * (turn < 0.12f ? turn / 0.12f : clamp01(1 - (turn - 0.12f) / 0.62f));
      float core = clamp01(size + 0.8f - d) * pulse, hot = clamp01(size - d) * (0.35f + 0.25f * load) * (piKnown ? 1 : 0.2f);
      float v = fminf(1, core * 0.8f + blade * (0.5f + 0.5f * load));
      addPlain(i, f * (c[0] * v + hot), f * (c[1] * v + hot), f * (c[2] * v + hot));
    }
  }

  static float mix(float a, float b, float k) { return a + (b - a) * k; }

  // The sun crosses the sky from left to right, then creeps back under the ground until sunrise
  void drawSun(double t, float f) {
    constexpr float GROUND = 11.5f;
    if (!skyKnown) { drawWaiting(t, f); return; }
    bool day = sunAt < 1;
    float along = day ? sunAt : sunAt - 1, high = sinf(along * (float)M_PI);
    float x = day ? 1 + 13 * along : 14 - 13 * along, y = day ? GROUND - 9 * high : GROUND + 1 + 2 * high;
    float light = day ? ease(high * 3.2f) : 0, glow = day ? 1 - ease((high - 0.1f) / 0.45f) : 1 - ease(high * 5);
    for (int i = 0; i < PIXELS; i++) {
      float px = i % N, py = i / N, up = clamp01((GROUND - py) / GROUND), c[3];
      float sky = clamp01(GROUND - py + 0.5f), near = expf(-fabsf(px - x) / 6) * (1 - up * 0.8f) * glow;
      c[0] = sky * (mix(0.004f, 0.02f, light) + near * 0.5f);
      c[1] = sky * (mix(0.006f, 0.12f + 0.08f * (1 - up), light) + near * 0.13f);
      c[2] = sky * (mix(0.05f, 0.42f, light) * (0.6f + 0.4f * up) + near * 0.02f);
      if (sky < 1) c[1] += (1 - sky) * mix(0.006f, 0.05f, light);  // the ground
      if (day) {
        float body = blob(px, py, x, y, 1.9f), halo = blob(px, py, x, y, 3.6f) * 0.35f, low = 1 - ease((high - 0.05f) / 0.5f);
        if (py > GROUND + 0.5f) body = halo = 0;
        float hide = 1 - body;
        c[0] = c[0] * hide + body + halo;
        c[1] = c[1] * hide + body * mix(0.72f, 0.3f, low) + halo * mix(0.6f, 0.2f, low);
        c[2] = c[2] * hide + body * mix(0.22f, 0.02f, low);
      } else {
        float ember = blob(px, py, x, y, 1.3f) * (0.3f + 0.06f * wave(t, 1.2));
        c[0] += ember; c[1] += ember * 0.2f;
      }
      addPlain(i, f * c[0], f * c[1], f * c[2]);
    }
  }

  void drawMoon(double t, float f) {
    if (!skyKnown) { drawWaiting(t, f); return; }
    static const float SEAS[][4] = {{-2.2f, -2.4f, 1.9f, .4f}, {1.3f, -2.6f, 1.5f, .35f}, {2.9f, -.4f, 1.3f, .35f}, {-3.4f, .8f, 1.7f, .3f}, {.6f, 3.9f, .9f, -.25f}};
    static const float STARS[][3] = {{1, 1, .8f}, {14, 2, 1.1f}, {13.5f, 13.5f, .6f}, {2, 14, 1.4f}, {8, 0, .5f}};
    constexpr float R = 6;
    bool waxing = moon < 180;
    float edge = cosf(moon * (float)M_PI / 180), lit = (1 - edge) / 2;
    for (int i = 0; i < PIXELS; i++) {
      float x = i % N - 7.5f, y = i / N - 7.5f, d = radius[i];
      float disc = clamp01(R + 0.5f - d);
      // The shadow's edge is half an ellipse. The lit side is on the right as the moon grows, seen from the north.
      float side = (waxing ? x : -x) * (south ? -1 : 1), half = sqrtf(fmaxf(0, R * R - y * y));
      float sun = clamp01((side - edge * half) / 1.1f + 0.5f) * clamp01(lit * 40);
      float sea = 1;
      for (auto& m : SEAS) sea -= m[3] * blob(south ? -x : x, south ? -y : y, m[0], m[1], m[2]);
      float v = disc * (sun * 0.8f * sea + 0.03f), halo = expf(-fmaxf(0, d - R) / 1.6f) * (1 - disc) * 0.10f * lit;
      float star = 0;
      for (auto& s : STARS) star += blob(i % N, i / N, s[0], s[1], 0.6f) * (0.16f + 0.10f * wave(t, s[2], s[0]));
      star *= 1 - disc;
      addPlain(i, f * (v + halo + star), f * (v * 0.86f + halo * 0.9f + star), f * (v * 0.62f + halo + star * 1.2f + disc * 0.012f + 0.008f));
    }
  }

  // Steel wool touched by a 9 volt battery: sparks creep along the strands, glow orange and die. Burnt wool grows back.
  float heat[PIXELS] = {}, burnt[PIXELS] = {}, untilSpark = 0, emberStep = 0;

  void drawEmber(float dt, float f) {
    constexpr float STEP = 0.05f;
    for (emberStep += dt; emberStep >= STEP; emberStep -= STEP) {
      untilSpark -= STEP;
      if (untilSpark <= 0) {
        int i = (int)(roll() * PIXELS);
        if (burnt[i] < 0.3f) { heat[i] = 1; burnt[i] = 1; }
        untilSpark = 0.08f + 0.5f * roll();
      }
      for (int i = 0; i < PIXELS; i++) {
        if (heat[i] > 0.45f) {  // still hot enough to light the strand next to it
          int dx = (int)(roll() * 3) - 1, dy = (int)(roll() * 3) - 1, x = i % N + dx, y = i / N + dy;
          if (x >= 0 && x < N && y >= 0 && y < N) {
            int j = y * N + x;
            float strand = hills(x * 0.45f + 70, y * 0.45f), along = clamp01(1 - fabsf(strand - 0.5f) * 7);
            if (burnt[j] < 0.25f && roll() < 0.035f + 0.60f * along) { heat[j] = 0.75f + 0.25f * roll(); burnt[j] = 1; }
          }
        }
        heat[i] *= 0.90f + 0.08f * roll();  // uneven cooling is the twinkle
        if (heat[i] < 0.004f) heat[i] = 0;
        burnt[i] = fmaxf(0, burnt[i] - STEP / 7);
      }
    }
    for (int i = 0; i < PIXELS; i++) {
      float h = heat[i], g = h * sqrtf(h);
      addPlain(i, f * h, f * g * 0.40f, f * g * g * 0.07f);
    }
  }

  // Conway's Game of Life, with edges that wrap around. On a grid this small every pattern ends up still or looping,
  // so once a picture repeats, a fresh starter (the B-heptomino) lands in the emptiest of a few random spots.
  uint16_t cells[N] = {};
  uint32_t seen[64] = {};  // no loop on 16x16 was longer than 64 steps in 20,000 random games
  int seenAt = 0;
  float lifeStep = 0, glow[PIXELS] = {};
  bool alive(int x, int y) const { return cells[y & 15] >> (x & 15) & 1; }

  void dropStarter() {
    static const int8_t SHAPE[7][2] = {{0, 0}, {2, 0}, {3, 0}, {0, 1}, {1, 1}, {2, 1}, {1, 2}};
    int bestX = 0, bestY = 0, fewest = 99;
    for (int k = 0; k < 6; k++) {
      int x = (int)(roll() * N), y = (int)(roll() * N), count = 0;
      for (int j = -1; j < 5; j++) for (int i = -1; i < 5; i++) count += alive(x + i, y + j);
      if (count < fewest) { fewest = count; bestX = x; bestY = y; }
    }
    int way = (int)(roll() * 8);
    for (auto& s : SHAPE) {
      int x = way & 1 ? 3 - s[0] : s[0], y = way & 2 ? 3 - s[1] : s[1];
      if (way & 4) { int swap = x; x = y; y = swap; }
      cells[(bestY + y) & 15] |= 1 << ((bestX + x) & 15);
    }
  }
  void stepLife() {
    uint16_t born[N] = {};
    uint32_t mark = 2166136261u;
    for (int y = 0; y < N; y++) {
      for (int x = 0; x < N; x++) {
        int n = -alive(x, y);
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) n += alive(x + i, y + j);
        if (n == 3 || (n == 2 && alive(x, y))) born[y] |= 1 << x;
      }
      mark = (mark ^ born[y]) * 16777619u;
      mark ^= mark >> 15;
    }
    memcpy(cells, born, sizeof cells);
    bool again = false;
    for (uint32_t s : seen) if (s == mark) again = true;
    seen[seenAt++ % 64] = mark;
    if (again) { dropStarter(); memset(seen, 0, sizeof seen); }
  }
  void drawLife(float dt, float f) {
    lifeStep += dt;
    if (lifeStep > 0.28f) { lifeStep = fmodf(lifeStep, 0.28f); stepLife(); }
    for (int i = 0; i < PIXELS; i++) {
      bool on = alive(i % N, i / N);
      glow[i] += ((on ? 1 : 0) - glow[i]) * fminf(1, dt * (on ? 14 : 5));  // quick to light, slower to fade
      if (glow[i] < 0.004f) glow[i] = 0;
      float v = glow[i], fresh = v * (1 - v) * 4;                          // cells flash paler as they change
      add(i, f * fresh * 0.04f, f * (v * v * 0.5f + fresh * 0.05f), f * (v * v * 0.9f + fresh * 0.06f));
    }
  }

  // A black hole: a dark middle, light bent into a ring around it, and a tilted disk of hot gas spiraling in.
  // The side that spins toward you is brighter.
  struct Clump { float out = 0, turn = 0; } clumps[6];

  void drawBlackHole(double t, float dt, float f) {
    constexpr float FLAT = 0.30f, LEAN = 0.38f, EDGE = 3.7f;
    const float cs = cosf(LEAN), sn = sinf(LEAN);
    float cx[6], cy[6], dim[6];
    for (int k = 0; k < 6; k++) {
      Clump& c = clumps[k];
      if (c.out < 4.6f) { c.turn = roll() * 2 * (float)M_PI; c.out = c.out == 0 ? 5 + 4.5f * roll() : 9.5f + roll(); }
      c.out -= dt * (0.22f + 2.2f / (c.out * c.out));                        // falls faster as it gets closer
      c.turn = fmodf(c.turn + dt * 15 / (c.out * sqrtf(c.out)), 2 * (float)M_PI);  // and orbits faster too
      cx[k] = c.out * cosf(c.turn); cy[k] = c.out * sinf(c.turn);
      dim[k] = clamp01((10.3f - c.out) * 0.8f) * clamp01((c.out - 4.5f) * 1.5f);
    }
    float breath = 0.92f + 0.08f * wave(t, 0.9);
    for (int i = 0; i < PIXELS; i++) {
      float x = i % N - 7.5f, y = i / N - 7.5f, r = radius[i];
      float u = x * cs - y * sn, v = x * sn + y * cs, w = v / FLAT, out = sqrtf(u * u + w * w);
      float side = 1 - 0.55f * u / fmaxf(out, 1);
      float gas = clamp01((out - 4.6f) * 1.2f) * clamp01((10.5f - out) / 3) * 0.30f * (5 / fmaxf(out, 3));
      for (int k = 0; k < 6; k++) {
        float dx = u - cx[k], dy = (w - cy[k]) * 0.6f, d = dx * dx + dy * dy;
        if (d < 9) gas += expf(-d / 1.7f) * 0.75f * dim[k];
      }
      if (v < 0) gas *= clamp01(r - EDGE);                                    // the far half goes behind the hole
      gas *= side;
      float q = (r - EDGE - 0.55f) / 0.6f, ring = expf(-q * q) * (0.80f - 0.35f * u / fmaxf(r, 1)) * breath;
      if (v > 0) ring *= 0.6f;
      float hot = clamp01((7.8f - out) / 3.5f);
      addPlain(i, f * (gas + ring), f * (gas * (0.20f + 0.32f * hot) + ring * 0.60f), f * (gas * 0.10f * hot + ring * 0.26f));
    }
  }

  // A glowing gas cloud with a star in it. The star swells, falls in, and goes supernova.
  // The blast wave leaves a new cloud behind it, in new colors, and it starts again.
  float novaAge = -1, novaX = 7.5f, novaY = 7.5f;
  int novaOld = 0, novaNew = 1, novaSeed = 0;

  void cloud(int look, int seed, float x, float y, float drift, float* c) const {
    static const float LOOKS[4][3][3] = {
        {{.45f, .02f, .55f}, {.95f, .10f, .28f}, {.02f, .28f, .55f}},   // violet, rose, blue
        {{.01f, .30f, .36f}, {.05f, .60f, .42f}, {.80f, .28f, .03f}},   // teal, sea green, amber
        {{.60f, .04f, .05f}, {1, .30f, .04f}, {.10f, .10f, .60f}},      // red, orange, indigo
        {{.03f, .08f, .60f}, {.10f, .50f, .85f}, {.70f, .06f, .45f}}};  // deep blue, sky, magenta
    float o = seed * 37.0f;
    float a = hills(x * 0.21f + o + drift, y * 0.21f + 9), b = hills(x * 0.33f + o, y * 0.33f - drift + 4200);
    float d = hills(x * 0.27f - drift * 0.7f + 4300, y * 0.27f + o);
    a = ease((a - 0.25f) * 1.6f); b = ease((b - 0.42f) * 2.2f); d = ease((d - 0.5f) * 2.4f);
    for (int k = 0; k < 3; k++) c[k] = 0.42f * a * LOOKS[look][0][k] + 0.62f * a * b * LOOKS[look][1][k] + 0.5f * d * LOOKS[look][2][k];
  }

  void drawNova(double t, float dt, float f) {
    constexpr float SWELL = 9, FALL = 13, BLAST = 14, END = 30;
    if (novaAge < 0 || novaAge >= END) {
      novaOld = novaAge < 0 ? (int)(roll() * 4) : novaNew;
      novaNew = (novaOld + 1 + (int)(roll() * 3)) % 4;
      novaSeed = novaAge < 0 ? (int)(roll() * 40) : novaSeed + 1;
      novaX = 5.5f + 4 * roll(); novaY = 5.5f + 4 * roll();
      novaAge = 0;
    }
    float s = novaAge, drift = (float)fmod(t * 0.13, 2048);
    novaAge += dt;
    float swell = ease((s - SWELL) / (FALL - SWELL)), fall = ease((s - FALL) / (BLAST - FALL)), since = s - BLAST;
    float star = clamp01(s / 3) * (0.55f + 0.12f * wave(t, 5.3) + 0.6f * swell) * (since < 0 ? 1 - 0.7f * fall : 0);
    float size = (0.75f + 1.5f * swell) * (1 - 0.65f * fall), hush = 1 - 0.75f * fall * (since < 0 ? 1 : 0);
    float burst = since < 0 ? 0 : ease(since / 0.35f) * expf(-fmaxf(0, since - 0.35f) * 1.8f);  // eases up, never a strobe
    float wide = 1.5f + 1.8f * ease(since / 1.2f), front = since < 0 ? -9 : 2 + 6.2f * powf(since, 0.55f);
    float shell = since < 0 ? 0 : ease(since / 0.35f) * expf(-since * 0.35f);
    float bloom = since < 0 ? 0 : 0.12f + 0.88f * ease((since - 0.8f) / 5) + 0.5f * ease((since - 2) / 3) * (1 - ease((since - 6) / 6));  // the new gas lights up slowly
    for (int i = 0; i < PIXELS; i++) {
      float x = i % N, y = i / N, d = hypotf(x - novaX, y - novaY), c[3], n[3];
      float behind = since < 0 ? 0 : ease((front - d) / 2.5f + 0.5f);
      if (behind < 1) cloud(novaOld, novaSeed, x, y, drift, c); else c[0] = c[1] = c[2] = 0;
      if (behind > 0) cloud(novaNew, novaSeed + 1, x, y, drift, n); else n[0] = n[1] = n[2] = 0;
      float lit = hush * (1 - behind) * (since < 0 ? 1 : 0.35f), fresh = behind * bloom;
      float g = expf(-(d * d) / (size * size)) * star, b = expf(-(d * d) / (wide * wide)) * burst;
      float q = (d - front) / 1.1f, edge = expf(-q * q) * shell;
      addPlain(i, f * (c[0] * lit + n[0] * fresh + g + b + edge * 0.90f), f * (c[1] * lit + n[1] * fresh + g * (0.85f - 0.5f * swell) + b * 0.80f + edge * 0.26f),
                  f * (c[2] * lit + n[2] * fresh + g * (0.7f - 0.6f * swell) + b * 0.62f + edge * 0.34f));
    }
  }

  // Turns everything drawn so far red. White comes out brighter than blue, so an iris still shows in an eye.
  float redMix = 0;
  void redden(float mix) {
    if (mix <= 0) return;
    for (auto& p : rgb) {
      float v = 0.4f * clamp01(p[0]) + 0.65f * clamp01(p[1]) + 0.4f * clamp01(p[2]);
      p[0] += (v - p[0]) * mix; p[1] *= 1 - mix; p[2] *= 1 - mix;
    }
  }

  void cover(float f) { for (auto& p : rgb) for (float& v : p) v *= 1 - f; }  // makes room for something on top

  // Light at a spot between LEDs, shared by the four around it, so slow things glide instead of jumping
  void dot(float x, float y, float r, float g, float b) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
      int px = ix + i, py = iy + j;
      if (px < 0 || px >= N || py < 0 || py >= N) continue;
      float k = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
      addPlain(py * N + px, r * k, g * k, b * k);
    }
  }

  // Fireworks: rockets climb and burst into sparks that slow down, fall and burn out
  struct Spark { float x, y, vx, vy, age, life; uint8_t color; bool gold; } sparks[130] = {};
  struct Rocket { float x, y, vx, top; bool up; } rockets[3] = {};
  int nextSpark = 0;
  float untilRocket = 0.2f;

  void burst(float x, float y) {
    int kind = (int)(roll() * 6), color = (int)(roll() * 6), second = roll() < 0.4f ? (int)(roll() * 6) : color;
    int count = kind == 1 ? 18 : 30;  // 1 is a ring, 2 is a slow gold willow, the rest are round
    float size = 9.5f + 5 * roll(), tilt = roll() * 2 * (float)M_PI;
    for (int i = 0; i < count; i++) {
      Spark& s = sparks[nextSpark++ % 130];
      float a = tilt + i * 2 * (float)M_PI / count, v = size * (kind == 1 ? 1 : 0.15f + 0.85f * roll());
      s = {x, y, v * cosf(a), v * sinf(a), 0, (kind == 2 ? 2.4f : 1.5f) + 0.6f * roll(), (uint8_t)(i % 2 ? second : color), kind == 2};
    }
  }
  void drawFireworks(float dt, float f) {
    static const float COLORS[6][3] = {{1, .10f, .08f}, {1, .42f, .05f}, {.10f, 1, .20f}, {.08f, .45f, 1}, {.70f, .10f, 1}, {1, .12f, .45f}};
    untilRocket -= dt;
    if (untilRocket <= 0) {
      for (auto& r : rockets) if (!r.up) { r = {3 + 9 * roll(), N, 1.6f * (roll() - 0.5f), 2.5f + 4.5f * roll(), true}; break; }
      untilRocket = party ? 0.25f + 0.5f * roll() : 0.5f + 1.0f * roll();
    }
    for (auto& r : rockets) {
      if (!r.up) continue;
      float speed = 3 + 1.6f * (r.y - r.top);  // slows down as it nears the top
      r.y -= speed * dt; r.x += r.vx * dt;
      dot(r.x, r.y, f * 0.9f, f * 0.5f, f * 0.15f);
      dot(r.x, r.y + 1, f * 0.35f, f * 0.12f, f * 0.02f);
      if (r.y <= r.top + 0.2f) { r.up = false; burst(r.x, r.y); }
    }
    for (auto& s : sparks) {
      if (s.age >= s.life) continue;
      s.age += dt;
      float drag = expf(-(s.gold ? 1.9f : 1.7f) * dt);
      s.vx *= drag; s.vy = s.vy * drag + (s.gold ? 3.2f : 2.4f) * dt;
      s.x += s.vx * dt; s.y += s.vy * dt;
      float left = clamp01(1 - s.age / s.life), v = f * left * sqrtf(left) * 1.5f, hot = f * expf(-s.age * 9) * 0.6f;
      const float* c = COLORS[s.color];
      if (s.gold) dot(s.x, s.y, v + hot, v * (0.25f + 0.25f * left) + hot, v * 0.04f + hot);
      else dot(s.x, s.y, v * c[0] + hot, v * c[1] + hot, v * c[2] + hot);
    }
  }

  // Fireflies: each keeps its own rhythm, but nudges it toward the flashes around it. That alone brings the whole
  // swarm into step, as in some real species (the Kuramoto model). Then they scatter and start over.
  static constexpr int FLIES = 24;
  struct Fly { float phase, pace, x, y, drift; } flies[FLIES] = {};
  float swarmAge = -1, together = 0;

  // Two robot eyes and no mouth. They dart around, blink, and now and then change mood.
  enum Mood { CALM, HAPPY, CURIOUS, SLEEPY, SURPRISED, MOODS };
  float eyesAge = -1, lookX = 0, lookY = 0, goalX = 0, goalY = 0, lookIn = 0, blinkIn = 0, blinkAge = 9, moodIn = 0, feel[MOODS] = {};
  int mood = CALM;
  struct Look { float x = 0, y = 0, open = 1, happy = 0, sad = 0, curious = 0, sleepy = 0, surprised = 0, hop = 0, mad = 0, wink = 0, shake = 0;
    float atX = 7.5f, atY = 7.5f, orb = 0; };  // the middle of the pair, and how far they've melted into one orb


  // Exploring: the eyes melt together into an orb, which roams the panel. It opens into small eyes here and there
  // for a look around, then flies back to the middle and opens all the way.
  enum Trip { HOME, ROAM, STOP };
  static constexpr int TAIL = 10, TRAIL = 24;
  static constexpr float TRAIL_STEP = 0.05f;
  int trip = HOME, legs = 0, tripKind = 0;
  float tripLeft = 0, orbX = 7.5f, orbY = 7.5f, orbVX = 0, orbVY = 0, toX = 7.5f, toY = 7.5f, melt = 1, pairSize = 1, nextSize = 1, trailAge = 0, trail[TRAIL][2] = {};
  bool peeking = false;  // the next place is one to open up at

  void nextPlace() {
    peeking = legs % 3 == 1;  // every third place gets a proper look
    for (int tries = 0; tries < 8; tries++) {
      if (peeking) { toX = 5.2f + 4.6f * roll(); toY = 3.4f + 8.2f * roll(); }  // small eyes still fit here
      else {
        toX = 2 + 11 * roll(); toY = 2 + 11 * roll();
        if (roll() < 0.6f) (roll() < 0.5f ? toX : toY) = roll() < 0.5f ? 1.6f : 13.4f;  // along a wall
      }
      if (hypotf(toX - orbX, toY - orbY) > (peeking ? 3.5f : 6)) break;
    }
  }
  void goHome() { trip = HOME; toX = toY = 7.5f; nextSize = 1; tripLeft = 7 + 6 * roll(); }

  void explore(double t, float dt) {
    if ((night || tripKind != eyeKind) && trip != HOME) goHome();  // bedtime, or someone picked other eyes and wants to see them
    if (night && tripLeft < 5) tripLeft = 5;
    tripKind = eyeKind;
    float far = hypotf(toX - orbX, toY - orbY), before = tripLeft;
    if (trip != ROAM || far < 1) tripLeft -= dt;
    if (trip == HOME) {
      if (before > 0.9f && tripLeft <= 0.9f) {  // first a look at where to go
        legs = shortTrip || roll() < 0.5f ? 3 : 6; shortTrip = false; nextPlace();
        float away = fmaxf(1, hypotf(toX - 7.5f, toY - 7.5f));
        goalX = (toX - 7.5f) / away; goalY = (toY - 7.5f) / away * 0.85f; lookIn = 1.2f; mood = CALM; moodIn = 5;
        float x = toX, y = toY; toX = toY = 7.5f; nextX = x; nextY = y;
      }
      if (tripLeft <= 0) { trip = ROAM; toX = nextX; toY = nextY; tripLeft = 0.25f; }
    } else if (tripLeft <= 0) {
      if (trip == ROAM && peeking) { trip = STOP; tripLeft = 3 + 1.8f * roll(); nextSize = 0.64f; mood = CALM; moodIn = 9; lookIn = 0.8f; goalX = goalY = 0; blinkIn = 1.5f; }
      else if (--legs <= 0) goHome();
      else { trip = ROAM; nextPlace(); tripLeft = 0.1f + 0.4f * roll(); }
    }
    // It opens once it's nearly there, and doesn't leave before it's an orb
    bool orb = trip == ROAM || (trip == HOME && hypotf(toX - orbX, toY - orbY) > 1.2f) || nextSize != pairSize || eyesAge < 0.7f;
    if (melt >= 1) pairSize = nextSize;  // they only change size while they're an orb
    melt = clamp01(melt + (orb ? dt / 0.8f : -dt / 0.75f));
    float dx = (toX - orbX) * 3, dy = (toY - orbY) * 3, speed = hypotf(dx, dy), most = 9 * ease((melt - 0.5f) / 0.5f) + 1.5f;
    if (speed > most) { dx *= most / speed; dy *= most / speed; }
    if (trip == ROAM && speed > 3) { float sway = 0.45f * wave(t, 2.7); float x = dx; dx -= dy * sway; dy += x * sway; }
    float turn = 1 - expf(-dt * 4.5f);
    orbVX += (dx - orbVX) * turn; orbVY += (dy - orbVY) * turn;
    orbX = fmaxf(1, fminf(14, orbX + orbVX * dt)); orbY = fmaxf(1, fminf(14, orbY + orbVY * dt));
    for (trailAge += dt; trailAge >= TRAIL_STEP; trailAge -= TRAIL_STEP) { memmove(trail[1], trail[0], sizeof trail - sizeof trail[0]); trail[0][0] = orbX; trail[0][1] = orbY; }
  }
  float nextX = 7.5f, nextY = 7.5f;

  void drawOrb(double t, float f) {
    float x[TAIL], y[TAIL], beat = (1 + 0.28f * wave(t, 2.6)) * (1 + 0.35f * (1 - ease(melt)));
    x[0] = orbX; y[0] = orbY;
    for (int k = 1; k < TAIL; k++) {
      float at = fmaxf(0, (k * 0.12f - trailAge) / TRAIL_STEP), part = at - floorf(at);
      int n = (int)at < TRAIL - 2 ? (int)at : TRAIL - 2;
      x[k] = trail[n][0] + (trail[n + 1][0] - trail[n][0]) * part; y[k] = trail[n][1] + (trail[n + 1][1] - trail[n][1]) * part;
    }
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

  void drawEyes(double t, float dt, float f) {
    if (eyesAge < 0) { lookX = lookY = goalX = goalY = 0; lookIn = 1.6f; blinkIn = 1.1f; blinkAge = 9; mood = CALM; moodIn = 7; memset(feel, 0, sizeof feel); eyesAge = 0;
      goHome(); orbX = orbY = 7.5f; orbVX = orbVY = 0; melt = 1; trailAge = 0; for (auto& p : trail) p[0] = p[1] = 7.5f; }  // it arrives as an orb
    eyesAge += dt;
    explore(t, dt);
    if ((lookIn -= dt) <= 0) {  // pick a new spot, often back at you
      float x = goalX;
      if (mood == SURPRISED || roll() < 0.3f) goalX = goalY = 0;
      else { goalX = roll() * 2 - 1; goalY = (roll() * 2 - 1) * 0.85f; }
      lookIn = mood == SLEEPY ? 2 + 2 * roll() : 0.5f + 2.2f * roll() * roll() + 0.4f * roll();
      if (fabsf(goalX - x) > 0.9f && roll() < 0.6f) blinkIn = 0;  // big moves usually come with a blink
    }
    if ((blinkIn -= dt) <= 0) { blinkAge = 0; blinkIn = roll() < 0.18f ? 0.32f : 1.8f + 4 * roll(); }
    blinkAge += dt;
    if ((moodIn -= dt) <= 0) {
      if (mood == CALM) { mood = 1 + (int)(roll() * 3.99f); moodIn = mood == SURPRISED ? 1.3f : 3 + 2 * roll(); if (mood == SURPRISED) lookIn = 0; }
      else { mood = CALM; moodIn = 4 + 6 * roll(); }
    }
    for (int m = 1; m < MOODS; m++) feel[m] += ((m == mood) - feel[m]) * (1 - expf(-dt * (m == SLEEPY ? 2.5f : 11)));
    float quick = 1 - expf(-dt * (mood == SLEEPY ? 5 : 17));
    lookX += (goalX - lookX) * quick; lookY += (goalY - lookY) * quick;

    Look l;
    l.x = lookX; l.y = lookY; l.happy = feel[HAPPY]; l.curious = feel[CURIOUS] * (goalX < 0 ? -1 : 1); l.sleepy = feel[SLEEPY]; l.surprised = feel[SURPRISED];
    l.open = (blinkAge < 0.09f ? 1 - blinkAge / 0.09f : ease((blinkAge - 0.12f) / 0.16f));
    l.atX = orbX; l.atY = orbY; l.orb = ease(melt);
    if (melt > 0.3f) drawOrb(t, f * ease((melt - 0.3f) / 0.55f));
    if (melt >= 1) return;
    tired = clamp01(tired + (night ? dt : -dt) / 2);
    if (tired <= 0) { paintEyes(l, f, pairSize); return; }
    Look z = sleepyLook(t, dt);  // night mode: each character gets sleepy in its own way
    z.atX = l.atX; z.atY = l.atY; z.orb = l.orb;
    float a = ease(tired), b = 1 - a;
    float *x = &l.x, *y = &z.x;
    for (size_t k = 0; k < sizeof(Look) / sizeof(float); k++) x[k] = x[k] * b + y[k] * a;
    paintEyes(l, f * (b + a * sleepyGlow), pairSize);
    if (nap > 0.8f && eyeKind != ROBOT) drawZs(napAge, f * a * (nap * 5 - 4) * 0.9f);
  }

  // How each character spends the night. They nod off, sleep for a while, and half wake up.
  float tired = 0, nap = 0, napAge = 0, napLeft = 6, sleepyGlow = 1, twitch = 0;
  bool napping = false;
  Look sleepyLook(double t, float dt) {
    struct Habit { float open, awake, asleep; };  // how open the eyes get, and about how long each part lasts, in seconds
    static const Habit HABITS[EYE_KINDS] = {{0.45f, 8, 22}, {0.55f, 9, 18}, {0.5f, 5, 34}, {0.5f, 9, 20}, {0.6f, 12, 11}, {0.5f, 3, 45}};
    const Habit& h = HABITS[eyeKind];
    if ((napLeft -= dt) <= 0) { napping = !napping; napLeft = (napping ? h.asleep : h.awake) * (0.7f + 0.6f * roll()); napAge = 0; }
    napAge += dt;
    nap = clamp01(nap + (napping ? dt / 2.2f : -dt / (eyeKind == ANGRY ? 0.12f : 0.9f)));  // Angry snaps awake
    float shut = ease(nap), breath = sinf((float)fmod(t * 1.35, 2 * M_PI));
    float nod = napping ? 0 : (float)fmod(napAge, 3.6) / 3.6f, droop = nod < 0.85f ? nod * nod : 0.72f * (1 - (nod - 0.85f) / 0.15f);  // lids sink, then jerk back up
    Look l;
    l.x = 0.4f * sinf((float)fmod(t * 0.45, 2 * M_PI)) * (1 - shut);
    l.y = 0.25f + 0.45f * droop + 0.3f * shut;
    l.open = h.open * (1 - 0.75f * droop) * (1 - shut);
    l.hop = 0.45f * breath * shut + 0.6f * droop;
    sleepyGlow = 1 + 0.35f * shut;  // night mode dims already, and thin closed lids need a little more to show
    if (eyeKind == ROBOT) sleepyGlow = 1 + shut * (0.25f + 0.3f * breath);        // powers down, and pulses on standby
    if (eyeKind == ROUND) l.y -= 1.1f * droop * (1 - shut);                           // its eyes roll up as it loses the fight
    if (eyeKind == CAT) { l.happy = shut; l.open = l.open * (1 - shut) + 0.85f * shut; l.y = 0.25f + 1.35f * shut; }  // two content little curves
    if (eyeKind == CYCLOPS && shut > 0.9f) {                                          // dreaming: the lid flutters now and then
      float d = (float)fmod(napAge, 6.5);
      if (d < 0.9f) { l.open = 0.09f + 0.07f * sinf(d * 34); l.x = 0.8f * sinf(d * 9); }
    }
    if (eyeKind == ANGRY) {                                                           // was not asleep. Who said that?
      float s = napping ? 9 : napAge, glare = ease(s / 0.08f) * (1 - ease((s - 1.6f) / 1.2f));
      l.open = l.open * (1 - glare) + 1.05f * glare; l.mad = glare; l.shake = 0.3f * glare * sinf((float)fmod(t * 34, 2 * M_PI)) * clamp01(1 - s); l.y *= 1 - glare; sleepyGlow = sleepyGlow * (1 - glare) + glare;
    }
    if (eyeKind == DROWSY) l.sad = 0.35f * (1 - shut);
    return l;
  }


  // Draws the chosen pair of eyes. x and y are where they look, from -1 to 1.
  // The LEDs on the very edge, around the eyes. Changes of color melt into each other.
  float frame[3] = {}, frameFade = 0;
  void drawBorder(float dt, float f) {
    if (border) {
      float to[3];
      if (border < 0) for (int k = 0; k < 3; k++) to[k] = eyeKind == ROUND || eyeKind == CYCLOPS ? color[k] : color[k] + (1 - color[k]) * 0.09f * color[2];  // the ring in a round eye, or the whole eye
      else if (border == 0xffffff) { to[0] = 0.86f; to[1] = 1; to[2] = 0.68f; }  // white, as measured on this panel
      else for (int k = 0; k < 3; k++) to[k] = (border >> (16 - 8 * k) & 255) / 255.0f;
      for (int k = 0; k < 3; k++) frame[k] += (to[k] - frame[k]) * (frameFade <= 0 ? 1 : fminf(1, dt * 6));
    }
    frameFade = clamp01(frameFade + (border ? dt : -dt) / 0.4f);
    // Dim enough that the eyes keep most of the power, and white, which needs the most, no more than the rest
    float a = f * frameFade, strong = 0.38f * fminf(1, 1.6f / fmaxf(0.1f, frame[0] + frame[1] + frame[2]));
    if (a > 0) for (int s = 0; s < EDGE; s++) for (int k = 0; k < 3; k++) { float& v = rgb[edgeSpot(s)][k]; v += (frame[k] * strong - v) * a; }
  }

  void paintEyes(const Look& l, float f, float size = 1) {
    struct Shape { float wide, tall, gap, goX, goY; };
    static const Shape SHAPES[EYE_KINDS] = {{2.35f, 3.7f, 3.75f, 1.5f, 2.6f}, {3.2f, 3.2f, 3.8f, 0.5f, 1.2f}, {3.4f, 3.1f, 3.95f, 0.5f, 1.4f},
                                            {5.6f, 5.4f, 0, 0.8f, 1}, {2.8f, 3.2f, 3.8f, 1.3f, 2.4f}, {2.8f, 3.5f, 3.75f, 1.3f, 2}};
    const Shape& k = SHAPES[eyeKind];
    float away = trip != HOME ? 1 - size : 0, spread = 1 + 0.45f * away, glance = 1 + 1.6f * away;  // small eyes out exploring need a clear gap, and to look around more
    bool one = eyeKind == CYCLOPS, ball = one || eyeKind == ROUND, lids = ball || eyeKind == CAT;
    float both = l.open * (1 - 0.6f * l.sleepy) * (eyeKind == DROWSY ? 0.5f + 0.4f * l.surprised + 0.35f * l.happy : 1);
    float slant = fmaxf(l.mad, eyeKind == ANGRY ? 1 - l.happy : 0) * (1 - l.sad) - l.sad;  // above 0 is angry, below is sad
    float apart = 1 - l.orb, happy = l.happy * apart, show = f * (1 - ease((l.orb - 0.45f) / 0.5f)), first[PIXELS];
    slant *= apart; both += (1 - both) * l.orb;
    for (int side = one ? 0 : -1; side <= 1; side += 2) {
      float open = side >= 0 ? both * (1 - l.wink) : both;
      float near = 1 + 0.13f * side * l.x;  // the eye on the side it looks toward gets bigger
      float wide = k.wide * near * (1 + 0.08f * l.surprised), tall = k.tall * near * (1 + (one ? 0.06f : 0.17f) * l.surprised - 0.12f * l.happy);
      if (l.curious != 0 && !one) tall *= 1 + fabsf(l.curious) * (side * l.curious > 0 ? 0.12f : -0.3f);
      wide += (2.1f / size - wide) * l.orb; tall += (2.1f / size - tall) * l.orb;
      float x = l.atX + apart * (l.shake + size * (side * k.gap * spread + k.goX * glance * l.x)), y = l.atY + apart * (size * (k.goY * l.y + 1.2f * l.sleepy + tall * (1 - open) * 0.25f) + l.hop);
      if (!lids) tall = fmaxf(0.55f, tall * open);
      float top = -tall + 1.6f * tall * (1 - open), low = fmaxf(top + 0.9f, tall - 0.4f * tall * (1 - open));  // lids that close over the eye
      for (int i = 0; i < PIXELS; i++) {
        float px = (i % N - x) / size, py = (i / N - y) / size, v, white = 0.09f;
        if (side < 0) first[i] = 0;
        if (!lids) v = eyeAt(px, py, wide, tall, 0);
        else {
          v = ball ? clamp01(0.5f + (1 - hypotf(px / wide, py / tall)) * wide) : clamp01(0.5f + (tall * (1 - px * px / (wide * wide)) - fabsf(py)) * 0.75f);
          if (v <= 0) continue;
          v *= clamp01(0.5f + py - top) * clamp01(0.5f + low - py);
          float awake = clamp01(open * 4 - 0.6f) * apart;
          if (ball) {  // a white ball with a colored ring and a dark middle
            float d = hypotf(px - l.x * wide * 0.4f, py - l.y * tall * 0.36f), dark = wide * (0.33f + 0.08f * l.surprised);
            white = 0.62f * (1 - awake * clamp01(0.5f + dark + wide * 0.24f - d));
            v *= 1 - awake * clamp01(0.5f + dark - d);
          } else {     // a slit that opens wide when surprised
            float slit = 1.05f + 0.8f * l.surprised, d = fabsf(px - l.x * 1.3f) / slit + fabsf(py - l.y * 0.4f) / (tall * 1.15f);
            v *= 1 - awake * clamp01(0.5f + (1 - d) * slit * 1.8f);
          }
        }
        if (happy > 0.01f) v *= cheekAt(px, py, wide, tall, happy);
        if (slant != 0) {  // a straight lid, low on the inside when angry and on the outside when sad
          float u = one ? -0.2f : fmaxf(-1, fminf(1, side * px / wide));
          v *= clamp01(0.5f + py + tall - tall * 0.44f * fabsf(slant) * (slant > 0 ? 1 - u : 1 + u));
        }
        if (side < 0) first[i] = v;
        else if (l.orb > 0 && !one) v = fmaxf(0, v - first[i]);  // where they melt together, they don't add up
        if (v > 0) add(i, show * v * white, show * v * white, show * v * (ball ? fmaxf(white, 0.8f) : 1));
      }
    }
  }
  static float blinkEvery(double t, float every) { float b = (float)fmod(t, every); return b < 0.09f ? 1 - b / 0.09f : ease((b - 0.12f) / 0.16f); }

  void drawZs(float s, float f) {  // Z's drift up
    float p = s * 0.6f, rise = p - floorf(p), v = f * sinf(rise * (float)M_PI) * 0.9f, z = 1.2f + 1.2f * rise, x0 = 9 + 3.2f * rise + 0.5f * sinf(rise * 9), y0 = 6.5f - 5.2f * rise;
    for (int i = 0; i < PIXELS && v > 0; i++) {
      float x = i % N - x0, y = i / N - y0;
      if (fabsf(x) > z + 0.5f || fabsf(y) > z + 0.5f) continue;
      float line = fmaxf(clamp01(1 - fabsf(fabsf(y) - z)), clamp01(1 - fabsf(x + y) * 0.75f));
      add(i, v * line * 0.5f, v * line * 0.5f, v * line);
    }
  }

  // Little lights that pop up around happy eyes
  void sparkle(float s, float f) {
    for (int n = 0; n < 7; n++) {
      float p = s * 1.5f + n * 0.37f, age = p - floorf(p);
      int turn = (int)floorf(p);
      float x = 1 + 13 * hash(n * 7 + 3, turn), y = hash(turn, n * 5 + 1) < 0.5f ? 1 + 2.2f * hash(turn + 9, n) : 12 + 2.2f * hash(turn + 9, n), v = f * sinf(age * (float)M_PI);
      static const float PARTY[3][3] = {{1, .35f, .02f}, {1, .06f, .3f}, {.1f, .9f, .25f}};
      dot(x, y, v * PARTY[n % 3][0], v * PARTY[n % 3][1], v * PARTY[n % 3][2]);
    }
  }

  static constexpr float ASK_THINK = 2.8f, ASK_NOD = 1.7f, ASK_PACE = 9;
  Line answer;
  int answered = 0;
  bool answerFits = false;
  float bigAnswer[PIXELS] = {};
  void drawAsk(float s, float f) {
    static const uint8_t COLORS[3][3] = {{20, 230, 50}, {255, 20, 20}, {255, 140, 0}};
    int sort = answered < YESES ? 0 : answered < YESES + NOES ? 1 : 2;
    float told = s - ASK_THINK, words = told - ASK_NOD;
    float eyes = 1 - ease(words / 0.25f), known = ease(told / 0.2f);
    if (words > 0) {
      if (answerFits) drawBig(bigAnswer, COLORS[sort], f * (1 - eyes));
      else { float moved = words * ASK_PACE; drawLine(answer, moved, 0, f * (1 - eyes), COLORS[sort]); }
    }
    if (eyes <= 0) return;
    Look l;  // first it looks up and thinks, with three little dots
    l.x = 0.6f * sinf(s * 1.7f) * (1 - known); l.y = -0.7f * (1 - known); l.curious = 0.6f * sinf(s * 1.7f) * (1 - known); l.hop = -1.5f * (1 - known);
    l.open = blinkEvery(s + 1.5f, 2.6f);
    for (int k = 0; k < 3; k++) { float v = f * (1 - known) * clamp01(sinf(s * 5 - k * 0.9f)) * ease(s / 0.4f); dot(5 + k * 2.5f, 13.5f, v * 0.3f, v * 0.5f, v); }
    if (sort == 0) { l.happy = known; l.hop += known * 1.3f * sinf(told * 11); }                                          // a nod
    if (sort == 1) { l.x += known * 0.95f * sinf(told * 10); l.sad = 0.5f * known; }                                       // a shake
    if (sort == 2) { l.curious += known * (sinf(told * 4) > 0 ? 1 : -1); l.x += known * 0.5f * sinf(told * 4); l.y -= 0.2f * known; }  // no idea
    paintEyes(l, f * eyes);
  }

  Act act = NO_ACT, acting = NO_ACT;
  double actAt = -9;
  float actFade = 0;
  void drawAct(double t, float f) {
    float s = (float)(t - actAt);
    if (acting == ASK) { drawAsk(s, f); return; }
    Look l;
    if (acting == CHEER) {
      l.surprised = 1 - ease((s - 0.25f) / 0.15f);
      l.happy = ease((s - 0.25f) / 0.15f);
      l.hop = 0.6f - 1.7f * l.happy * fabsf(sinf(s * 6.5f));
      sparkle(s, f * l.happy);
    } else if (acting == LOVE) {  // hearts, beating
      static const char* HEART[8] = {".##.##.", "###.###", "#######", "#######", ".#####.", "..###..", "...#...", "......."};
      float beat = fmodf(s, 0.9f), pump = expf(-beat * 8) + (beat > 0.22f ? 0.7f * expf(-(beat - 0.22f) * 8) : 0);
      float v = f * (0.5f + 0.5f * fminf(1, pump)), lift = 0.5f - 0.8f * fminf(1, pump);
      for (int y = 0; y < 7; y++) for (int x = 0; x < 7; x++) if (HEART[y][x] == '#')
        for (int side = 0; side < 2; side++) dot(x + side * 9, y + 4.5f + lift, v, v * 0.03f, v * 0.16f);
      return;
    } else if (acting == STARRY || acting == DIZZY) {  // shapes instead of eyes
      float grow = ease(s / 0.3f);
      for (int side = -1; side <= 1; side += 2) for (int i = 0; i < PIXELS; i++) {
        float v = 0;
        if (hypotf(i % N - 7.5f - side * 3.9f, i / N - 7.5f) > 4.7f) continue;  // too far to matter
        for (int k = 0; k < 9; k++) {  // nine spots in each light, for smooth edges
          float px = i % N - 7.5f - side * 3.9f + (k % 3 - 1) / 3.0f, py = i / N - 7.5f + (k / 3 - 1) / 3.0f;
          float d = hypotf(px, py), a = atan2f(px, -py);
          if (acting == STARRY) {
            float turn = fabsf(fmodf(a + side * s * 0.9f + 20 * (float)M_PI, 0.4f * (float)M_PI) / (0.2f * (float)M_PI) - 1);  // 1 at a point, 0 between two
            v += d < grow * (1.75f + 2.35f * turn * turn);
          } else v += d < 3.7f * grow && sinf(a + side * (d * 2.0f - s * 7)) > -0.1f;
        }
        v *= f / 9;
        if (v <= 0) continue;
        if (acting == STARRY) { float glint = 0.75f + 0.25f * wave(s, 7, side); addPlain(i, v * glint, v * 0.5f * glint, v * 0.03f); }
        else add(i, v * 0.09f, v * 0.09f, v);
      }
      if (acting == STARRY) sparkle(s, f * 0.7f);
      return;
    } else if (acting == COOL) {  // sunglasses drop on, then catch the light
      float drop = -12 * (1 - ease(s / 0.45f)), glint = (float)fmod(s, 2.2) * 22 - 14;
      for (int i = 0; i < PIXELS; i++) {
        float x = i % N - 7.5f, y = i / N - 5.5f - drop, bar = clamp01(1.3f - fabsf(y));
        float lens = 0;
        for (int side = -1; side <= 1; side += 2) {
          float px = fabsf(x - side * 4) / 3.4f, low = 5.6f * sqrtf(fmaxf(0, 1 - px * px * px));
          lens = fmaxf(lens, px < 1.1f ? clamp01(0.5f + low - y) * clamp01(0.5f + y) : 0);
        }
        float shine = lens * clamp01(1.2f - fabsf(x + y * 0.8f - glint) * 0.7f), v = fmaxf(bar, lens * 0.55f);
        add(i, f * (v * 0.05f + shine), f * (v * 0.05f + shine), f * fmaxf(v, shine));
      }
      return;
    } else if (acting == LAUGH) {
      l.happy = ease(s / 0.2f);
      l.hop = 0.9f - 1.3f * fabsf(sinf(s * 13)) * (0.6f + 0.4f * sinf(s * 2.4f));
    } else if (acting == CRY) {
      l.sad = ease(s / 0.4f); l.y = 0.3f; l.hop = -1.6f * l.sad; l.open = 0.8f; l.shake = 0.25f * sinf(s * 17) * l.sad;
      for (int n = 0; n < 6; n++) {  // tears
        float p = s * 1.1f + n / 3.0f + (n % 2) * 0.17f, fall = p - floorf(p), v = f * clamp01(s * 2 - 1) * clamp01(fall * 6);
        float x = 7.5f + (n % 2 ? 1 : -1) * 4.4f, y = 8.5f + 8.5f * fall * fall;
        dot(x, y, v * 0.35f, v * 0.7f, v); dot(x, y - 0.9f, v * 0.15f, v * 0.35f, v * 0.6f);
      }
    } else if (acting == MAD) {
      l.mad = ease(s / 0.25f); l.shake = 0.5f * sinf(s * 34) * clamp01(s * 3 - 1) * clamp01(1.5f - fmodf(s, 1.6f)); l.y = 0.2f;
      float keep[3]; memcpy(keep, color, sizeof keep);
      color[0] = 1; color[1] = 0.04f + 0.1f * (1 - l.mad); color[2] = 0.02f;  // red, whatever the color is
      paintEyes(l, f);
      memcpy(color, keep, sizeof keep);
      return;
    } else if (acting == SHOCKED) {
      l.surprised = 1.5f * ease(s / 0.12f); l.shake = 0.35f * sinf(s * 40) * expf(-s * 1.2f); l.hop = -1.2f * expf(-s * 5);
      l.open = s > 2 ? blinkEvery(s - 2, 0.55f) : 1;  // did that just happen?
    } else if (acting == WINK) {
      l.wink = ease((s - 0.7f) / 0.1f) * (1 - ease((s - 1.5f) / 0.15f)) + ease((s - 2.4f) / 0.1f) * (1 - ease((s - 3.2f) / 0.15f));
      l.x = 0.25f; l.curious = -0.6f * l.wink;
    } else if (acting == ZZZ) {
      l.open = 1 - ease(s / 1.2f); l.y = 0.5f; l.hop = 1 + 0.4f * sinf(s * 1.6f);
      if (s > 1) drawZs(s - 1, f);
    } else {
      l.sad = ease(s / 0.4f);
      l.y = 0.75f * ease(s / 0.6f);
      l.x = 0.55f * sinf(s * 3) * ease(s / 0.6f);  // a slow "no"
      l.open = 0.85f * blinkEvery(s + 1, 2.4f);
    }
    paintEyes(l, f);
  }

  // Peek-a-boo: up from the bottom edge, a look each way, then back down
  float peekIn = 200;
  float nextPeek() { static const float EVERY[4] = {1e9f, 900, 300, 90}; return EVERY[peeks < 0 || peeks > 3 ? 0 : peeks] * (0.6f + 0.8f * roll()); }
  void drawPeek(double t, float f) {
    float s = (float)(t - actAt), up = ease(s / 0.3f) * (1 - ease((s - 3.2f) / 0.25f));
    Look l;
    l.x = -0.9f * ease((s - 0.6f) / 0.1f) + 1.8f * ease((s - 1.4f) / 0.12f) - 0.9f * ease((s - 2.2f) / 0.1f);
    l.open = s > 2.4f ? blinkEvery(s - 2.4f, 9) : 1;
    l.surprised = 0.6f * ease((s - 2.7f) / 0.1f);  // oh no, you saw
    l.hop = 4.3f + 9 * (1 - up);
    if (current == EYES) cover(f);
    for (int i = 0; i < PIXELS; i++) {  // room for them, fading out toward the top
      float dark = f * clamp01((i / N - (7.5f + l.hop - 6.2f)) / 2.5f);
      for (float& v : rgb[i]) v *= 1 - dark;
    }
    paintEyes(l, f);
  }

  // Hyperspace: drifting stars, then a jump. Close stars are bright and quick, far ones dim and slow.
  static constexpr int STARS = 22;
  struct Star { float angle, off, z; } stars[STARS];
  float jumpAt = -1;  // seconds into the trip, below 0 before it starts
  void newStar(Star& k, float z) { k.angle = roll() * 2 * (float)M_PI; k.off = 0.7f + 2.6f * roll(); k.z = z; }
  void drawHyperspace(float dt, float f) {
    if (jumpAt < 0) { for (auto& k : stars) newStar(k, 0.1f + 0.9f * roll()); jumpAt = 0; }
    jumpAt += dt;
    if (jumpAt > 20) jumpAt = 0;
    float s = jumpAt, wind = ease((s - 8) / 2.2f) * (1 - ease((s - 10.2f) / 0.1f));     // the stars stretch before the jump
    float jump = ease((s - 10.2f) / 0.25f) * (1 - ease((s - 16.4f) / 0.5f)), speed = 0.16f - 0.13f * wind + 1.5f * jump;
    float flash = s > 10.2f ? expf(-(s - 10.2f) * 4) : 0, out = s > 16.6f ? expf(-(s - 16.6f) * 5) : 0;
    for (int i = 0; i < PIXELS; i++) {
      float d = radius[i], swirl = 0.5f + 0.5f * sinf(angle[i] * 2 * (float)M_PI * 3 + d * 0.5f - s * 5);
      float haze = jump * (0.02f + 0.13f * swirl * clamp01(d / 7)), heart = jump * 0.4f * expf(-d * d / 2.5f) + 0.5f * flash * expf(-d * d / 60) + 0.3f * out * expf(-d * d / 30);
      add(i, f * heart * 0.8f, f * heart * 0.8f, f * (haze + heart));
    }
    for (auto& k : stars) {
      k.z -= speed * dt * (0.4f + k.z);
      if (k.z < 0.03f || k.off / k.z > 13) newStar(k, 0.85f + 0.15f * roll());
      float far = k.z + 0.02f + 0.55f * wind * k.z + 0.35f * jump, r1 = k.off / k.z, r0 = k.off / far, near = clamp01(1.15f - k.z);
      float c = cosf(k.angle), n = sinf(k.angle), v = f * (0.02f + 0.05f * wind + 0.10f * jump + 1.05f * near * near * near) * ease((1 - k.z) * 8);
      int steps = std::min(14, 1 + (int)((r1 - r0) / 0.7f));
      for (int i = 0; i < steps; i++) {
        float p = steps == 1 ? 1 : i / (steps - 1.0f), r = r0 + (r1 - r0) * p, x = 7.5f + c * r, y = 7.5f + n * r, b = v * (0.15f + 0.85f * p * p), white = 0.75f - 0.45f * jump;
        tintDot(x, y, b * white, b * white, b);
        if (k.z < 0.22f && i == steps - 1) tintDot(x + 0.7f * c, y + 0.7f * n, b * white, b * white, b);  // the nearest ones are bigger
      }
    }
  }
  // Like dot, in the chosen color
  void tintDot(float x, float y, float r, float g, float b) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
      int px = ix + i, py = iy + j;
      if (px < 0 || px >= N || py < 0 || py >= N) continue;
      float w = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
      add(py * N + px, r * w, g * w, b * w);
    }
  }

  // Aquarium: small bright fish by the glass, dim soft shapes far behind them
  static constexpr int FISH = 7;
  struct Fish { float x, y, way, speed, near, phase; int paint; } fish[FISH];
  bool swimming = false;
  float tank[PIXELS][3];
  void newFish(int n, bool anywhere) {
    static const float NEAR[FISH] = {0, 0.1f, 0.2f, 0.3f, 0.5f, 0.9f, 1};
    Fish& k = fish[n];
    k.near = NEAR[n];
    k.way = roll() < 0.5f ? -1 : 1;
    k.speed = (0.5f + 1.7f * k.near) * (0.75f + 0.5f * roll());
    k.y = 2.5f + 9.5f * roll();
    k.phase = roll() * 7;
    k.paint = (int)(roll() * 4.99f);
    if (n >= FISH - 2) {  // the two by the glass keep apart, in different colors
      k.y = n == FISH - 1 ? 3 + 3 * roll() : 8.5f + 3 * roll();
      if (k.paint == fish[n == FISH - 1 ? n - 1 : n + 1].paint) k.paint = (k.paint + 1) % 5;
    }
    float edge = n < 2 ? 7 : 4;
    k.x = anywhere ? roll() * N : k.way > 0 ? -edge - 5 * roll() : N + edge + 5 * roll();
  }
  void drawAquarium(double t, float dt, float f) {
    if (!swimming) { for (int n = 0; n < FISH; n++) newFish(n, true); swimming = true; }
    for (int i = 0; i < PIXELS; i++) {  // water, lighter at the top, with light slanting down
      float x = i % N, y = i / N, deep = y / 15, ray = 0.5f + 0.5f * wave(t, 0.35, x * 0.55f + y * 0.28f) * wave(t, 0.23, 1 - x * 0.31f - y * 0.15f);
      float light = (1 - deep) * (1 - deep);
      tank[i][0] = 0.004f; tank[i][1] = 0.006f + 0.075f * light * (0.3f + ray); tank[i][2] = 0.03f + 0.13f * light * (0.4f + 0.9f * ray);
    }
    auto over = [&](int i, float r, float g, float b, float c) { float* p = tank[i]; p[0] += (r - p[0]) * c; p[1] += (g - p[1]) * c; p[2] += (b - p[2]) * c; };
    static const float PAINT[5][3] = {{1, 0.2f, 0.01f}, {1, 0.55f, 0.02f}, {1, 0.06f, 0.22f}, {0.1f, 0.85f, 0.3f}, {0.75f, 0.8f, 0.9f}};
    for (int n = 0; n < FISH; n++) {  // from the back to the glass
      Fish& k = fish[n];
      k.x += k.way * k.speed * dt * (1 + 0.35f * wave(t, 0.9, k.phase));
      bool giant = n < 2;
      if (k.way > 0 ? k.x > N + (giant ? 8 : 5) : k.x < -(giant ? 8 : 5)) newFish(n, false);
      if (n == 2) for (int w = 0; w < 4; w++) for (int y = 7; y < N; y++) {  // weeds stand between the big ones and the rest
        static const float AT[4] = {1.2f, 3.4f, 12.2f, 14.6f}, REACH[4] = {7, 4.5f, 5.5f, 8};
        float up = 15.5f - y, at = AT[w] + 0.13f * up * wave(t, 0.8, w * 1.7 - up * 0.35);
        for (int x = 0; x < N; x++) {
          float c = clamp01(1.1f - fabsf(x - at)) * clamp01(REACH[w] - up);
          if (c > 0) over(y * N + x, 0.004f, 0.05f + 0.009f * up, 0.025f, c * 0.8f);
        }
      }
      float size = giant ? 4.6f - n : 0.9f + 1.7f * k.near, high = size * (giant ? 0.42f : 0.58f), soft = giant ? 2.2f : 1.4f - 0.6f * k.near, shown = giant ? 0.5f : 0.4f + 0.6f * k.near;
      float y0 = k.y + 0.7f * wave(t, 0.5, k.phase), wag = wave(t, giant ? 1.6 : 6 + 3 * k.speed, k.phase);
      const float* p = PAINT[k.paint];
      float far = 1 - k.near;  // far fish fade into the water's blue
      float r = giant ? 0.006f : p[0] * (1 - 0.85f * far), g = giant ? 0.045f + 0.015f * n : p[1] * (1 - 0.6f * far) + 0.06f * far, b = giant ? 0.12f : p[2] * (1 - 0.5f * far) + 0.14f * far;
      for (int i = 0; i < PIXELS; i++) {
        float dx = (i % N - k.x) * k.way, dy = i / N - y0;  // dx runs toward the nose
        if (fabsf(dy) > high + 3 || dx > size + 3 || dx < -size * 2.2f - 3) continue;
        float body = clamp01(0.5f + (1 - hypotf(dx / size, dy / high)) * high / soft);
        float back = (-dx - size * 0.9f) / size;  // 0 where the tail joins, 1 at its tips
        float swing = dy - wag * 0.4f * size * clamp01(back), fork = clamp01(0.5f + (fabsf(swing) - (back - 0.75f) * 3 * high) / soft);
        float tail = clamp01(0.5f + (high * (0.12f + 1.05f * back) - fabsf(swing)) / soft) * clamp01(0.7f + back * size) * clamp01(0.5f + (1 - back) * size) * fork;
        float c = fmaxf(body, tail * 0.75f) * shown;
        if (c > 0) over(i, r, g, b, c);
        if (k.near > 0.8f) { float e = hypotf(dx - size * 0.45f, dy + high * 0.15f); if (e < 1) over(i, 0, 0, 0.01f, clamp01(1.1f - e) * 0.9f); }  // an eye, on the near ones
      }
    }
    for (int i = 0; i < PIXELS; i++) addPlain(i, f * tank[i][0], f * tank[i][1], f * tank[i][2]);
    for (int n = 0; n < 5; n++) {  // bubbles speed up as they rise
      float p = (float)fmod(t * 0.17 + n * 0.23, 1), v = f * 0.45f * clamp01(p * 6) * clamp01((1 - p) * 8);
      dot(3.2f + (n % 2) * 8.6f + 0.5f * sinf(p * 15 + n), 15 - 15 * p * (0.6f + 0.4f * p), v * 0.45f, v * 0.8f, v);
    }
  }

  void drawFireflies(double t, float dt, float f) {
    float many = 3 + dial[FLY_COUNT] * 0.21f + 0.001f;
    if (!(tune[FLY_RANDOM] & 1)) many = floorf(many);
    int count = std::min(FLIES, (int)ceilf(many)), across = count > 14 ? 5 : count > 6 ? 4 : 3;
    float gap = 15.2f / across, down = 14.5f / ((count + across - 1) / across);
    if (swarmAge < 0 || together > 11) {
      for (int k = 0; k < FLIES; k++) {
        if (swarmAge < 0) { flies[k].drift = roll() * 100; flies[k].x = -99; }
        flies[k].phase = roll();
        flies[k].pace = 0.42f * (1 + 0.16f * (roll() - 0.5f));  // flashes a second
      }
      swarmAge = together = 0;
    }
    swarmAge += dt;
    float cx = 0, cy = 0;
    for (int n = 0; n < count; n++) { cx += cosf(flies[n].phase * 2 * (float)M_PI) / count; cy += sinf(flies[n].phase * 2 * (float)M_PI) / count; }
    float agree = sqrtf(cx * cx + cy * cy), pace = powf(2.6f, dial[FLY_PACE] / 50.0f - 1), pull = 0.11f * dial[FLY_SYNC] / 50.0f * pace * ease((swarmAge - 6) / 22);
    if (agree > 0.93f) together += dt;
    for (int i = 0; i < PIXELS; i++) { float low = clamp01((i / N - 10) / 5.0f); addPlain(i, 0, f * 0.010f * low, f * (0.006f + 0.004f * low)); }
    for (int n = 0; n < count; n++) {
      Fly& k = flies[n];
      float a = k.phase * 2 * (float)M_PI;
      k.phase += dt * (k.pace * pace + pull * (cy * cosf(a) - cx * sinf(a)));
      k.phase -= floorf(k.phase);
      // a loose grid, so they don't bunch up, with each one wandering around its spot
      float homeX = gap * (n % across + 0.5f) + (n / across % 2 ? 0.65f : -0.65f) - 0.1f, homeY = down * (n / across + 0.5f) + 0.2f;
      if (k.x < -50) { k.x = homeX; k.y = homeY; }
      k.x += (homeX - k.x) * fminf(1, dt * 1.2f); k.y += (homeY - k.y) * fminf(1, dt * 1.2f);  // they fly over when the swarm changes size
      float x = k.x + 1.5f * wave(t, 0.31 + n * 0.017, k.drift), y = k.y + 1.4f * wave(t, 0.27 + n * 0.013, k.drift * 1.7);
      float p = k.phase, v = f * fminf(1, many - n) * (0.03f + (p < 0.06f ? ease(p / 0.06f) : expf(-(p - 0.06f) * 9)));
      for (int j = -2; j <= 3; j++) for (int i = -2; i <= 3; i++) {
        int px = (int)floorf(x) + i, py = (int)floorf(y) + j;
        if (px < 0 || px >= N || py < 0 || py >= N) continue;
        float b = v * blob(px, py, x, y, 1.05f);
        addPlain(py * N + px, b * 0.72f, b * 0.95f, b * 0.10f);
      }
    }
  }

  // Falling sand: grains pour in and pile up, sliding off anything steep. When it's full, the floor opens.
  uint8_t sand[PIXELS] = {};                 // 0 is empty, otherwise a color
  float sandShade[PIXELS][3] = {}, sandStep = 0, sandPause = 0, sandHue = 0, gapWidth = 0;
  bool draining = false;
  int stuck = 0;

  void drawSand(double t, float dt, float f) {
    constexpr float STEP = 1 / 18.0f;
    for (sandStep += dt; sandStep >= STEP; sandStep -= STEP) {
      if (sandPause > 0) { sandPause -= STEP; continue; }
      int count = 0;
      for (uint8_t g : sand) count += g != 0;
      if (draining) {
        gapWidth = fminf(9, gapWidth + STEP * 2.5f);
        for (int x = 0; x < N; x++) if (fabsf(x - 7.5f) < gapWidth) sand[(N - 1) * N + x] = 0;
        if (!count) { draining = false; sandPause = 0.8f; sandHue = roll() * 250; continue; }
      }
      for (int y = N - 2; y >= 0; y--) {
        bool fromLeft = roll() < 0.5f;
        for (int k = 0; k < N; k++) {
          int x = fromLeft ? k : N - 1 - k, at = y * N + x, to = at + N;
          if (!sand[at]) continue;
          if (sand[to]) {
            int side = roll() < 0.5f ? 1 : -1;
            if (x + side < 0 || x + side >= N || sand[to + side] || sand[at + side]) side = -side;
            if (x + side < 0 || x + side >= N || sand[to + side] || sand[at + side]) continue;
            to += side;
          }
          sand[to] = sand[at]; sand[at] = 0;
        }
      }
      if (!draining) {
        int x = (int)lroundf(7.5f + 5.5f * wave(t, 0.35) * (0.75f + 0.25f * wave(t, 0.13, 2)));
        stuck = sand[x] ? stuck + 1 : 0;  // the last grain could not fall, so the pile reaches the top
        if (count > 185 || stuck > 2) { draining = true; gapWidth = 0; stuck = 0; sandPause = 1.2f; }
        else if (!sand[x] && roll() < 0.5f) { sandHue = fmodf(sandHue + 0.55f, 250); sand[x] = 1 + (uint8_t)fmodf(sandHue + 10 * roll(), 250); }
      }
    }
    for (int i = 0; i < PIXELS; i++)
      for (int c = 0; c < 3; c++) {
        float to = 0;
        if (sand[i]) {
          float full = clamp01(fabsf(fmodf((sand[i] - 1) / 250.0f * 6 + (c == 0 ? 0 : c == 1 ? 4 : 2), 6) - 3) - 1);
          to = 0.42f * full * full + 0.02f;
        }
        float& v = sandShade[i][c];
        v += (to - v) * fminf(1, dt * 16);
        if (v < 0.002f) v = 0;
        rgb[i][c] += f * v;
      }
  }

  // The game's inner workings
  static constexpr int LONGEST = 99;
  uint8_t pattern[LONGEST] = {};
  int pad = -1;
  double padUntil = 0, gameAt = 0;
  float gameFade = 0, partyFade = 0;

  void setGame(GameState s, double t) { game = s; gameAt = t; }
  double overAt = -1;
  void stepArcade(double t, float dt) {
    if (game == STACKER) stacker.step(dt); else if (game == BLOCKS) blocks.step(dt); else cups.step(dt);
    if (!arcadeOver()) return;
    if (overAt < 0) { overAt = t; int& best = bestOf(game); best = std::max(best, score()); }
    double s = t - overAt;
    if (s > 1.1 && actAt < overAt) react(score() > bestBefore ? CHEER : DROOP, t);
    if (s > 30) endGame();
  }
  void drawNumber(int n, float f) {
    char digits[8]; snprintf(digits, sizeof digits, "%d", n);
    int count = strlen(digits), pitch = count > 2 ? 5 : 6, left = (N + 1 - count * pitch) / 2;
    for (int d = 0; d < count; d++) for (int x = 0; x < 5; x++) for (int y = 0; y < 7; y++)
      if (LETTERS[digits[d] - ' '][x] >> y & 1) { int at = left + d * pitch + x; if (at >= 0 && at < N) add((y + 4) * N + at, f * 0.3f, f * 0.3f, f); }
  }
  void stepGame(double t, float dt) {
    if (arcade()) { stepArcade(t, dt); return; }
    float s = (float)(t - gameAt);
    if (game == GET_READY && s > 1.2f) { gameRound = 1; pattern[0] = (uint8_t)(roll() * 4); setGame(WATCH, t); }
    else if (game == WATCH) {
      float on = fmaxf(0.24f, 0.56f - 0.03f * gameRound), each = on + 0.16f;  // faster every round
      int k = (int)(s / each);
      if (k >= gameRound) { pad = -1; gameGot = 0; setGame(YOUR_TURN, t); }
      else { pad = pattern[k]; padUntil = gameAt + k * each + on; }
    } else if (game == YOUR_TURN && s > 20) setGame(GAME_OVER, t);
    else if (game == RIGHT && s > 1.1f) {
      if (gameRound >= LONGEST) { setGame(GAME_OVER, t); return; }
      pattern[gameRound++] = (uint8_t)(roll() * 4);
      setGame(WATCH, t);
    } else if (game == GAME_OVER && s > 20) endGame();
    else if (game == GAME_OVER && s > 2.6f && actAt < gameAt) react(gameBest > bestBefore ? CHEER : DROOP, t);
    else if (game == PICTURE && s > 30) endGame();
  }
  int bestBefore = 0;
  float shade[PIXELS][3] = {};
  bool picturing = false;
  GameState shownGame = NO_GAME;
  void drawGame(double t, float f) {
    if (game != NO_GAME) { picturing = game == PICTURE; shownGame = game; }  // remembered while it fades out
    if (shownGame >= STACKER) {
      bool done = overAt >= 0 && t - overAt > 2.5;  // the score waits behind the eyes
      if (done) drawNumber(scoreOf(shownGame), f);
      else if (shownGame == STACKER) stacker.draw(rgb, f);
      else if (shownGame == BLOCKS) blocks.draw(rgb, f);
      else cups.draw(rgb, f);
      return;
    }
    if (picturing) {
      for (int i = 0; i < PIXELS; i++) for (int c = 0; c < 3; c++) {
        float& v = shade[i][c];
        v += (picture[i * 3 + c] / 255.0f - v) * 0.3f;
        if (v < 0.002f) v = 0;
        rgb[i][c] += v * f;
      }
      return;
    }
    static const float PADS[4][3] = {{.03f, .40f, 1}, {1, .08f, .36f}, {1, .48f, 0}, {.05f, .85f, .16f}};
    float s = (float)(t - gameAt);
    for (int k = 0; k < 4; k++) {
      bool lit = pad == k && t < padUntil;
      float v = 0.05f;
      if (game == RIGHT) v = 0.05f + 0.5f * ease(s / 0.25f) * (1 - ease((s - 0.35f) / 0.5f));
      if (game == GAME_OVER) v = s < 2.4f && k == pattern[gameGot < LONGEST ? gameGot : 0] ? 0.05f + 0.95f * (0.5f - 0.5f * cosf(s * 2 * (float)M_PI / 0.8f)) : 0.05f;
      if (lit && game != GAME_OVER) v = 1;
      padGlow[k] += (v - padGlow[k]) * 0.45f;
      float x0 = k % 2 ? 11.5f : 3.5f, y0 = k / 2 ? 11.5f : 3.5f;
      for (int i = 0; i < PIXELS; i++) {
        float dx = fmaxf(0, fabsf(i % N - x0) - 1.6f), dy = fmaxf(0, fabsf(i / N - y0) - 1.6f);
        float in = clamp01(2.1f - sqrtf(dx * dx + dy * dy)) * padGlow[k] * f;
        if (in > 0) addPlain(i, in * PADS[k][0], in * PADS[k][1], in * PADS[k][2]);
      }
    }
  }
  float padGlow[4] = {};

  // Each photo stays for 10 seconds, then melts into the next
  int photoAt = 0;
  double photoFrom = 0;
  float photo[PIXELS * 3] = {};
  void drawPhotos(double t, float dt, float f) {
    if (t - photoFrom > 10) { photoFrom = t; photoAt++; }
    if (!photoCount) return;
    photoAt %= photoCount;
    float k = 1 - expf(-dt * 4);
    for (int i = 0; i < PIXELS * 3; i++) photo[i] += (photos[photoAt][i] / 255.0f - photo[i]) * k;
    for (int i = 0; i < PIXELS; i++) addPlain(i, f * photo[i * 3], f * photo[i * 3 + 1], f * photo[i * 3 + 2]);
  }

  // The page's address. A QR code can't work here: the smallest one a phone reads is 21 squares wide, plus a border.
  Line address, message;

  // A short message, like 44 or Hi, stands still and grows to fill the panel. Only a longer one scrolls.
  bool textFits = false;
  float bigText[PIXELS] = {};  // how much of each light the letters cover
  void sizeText() { textFits = fitBig(message, bigText); }
  static bool fitBig(const Line& line, float* big) {
    int from = 0, to = line.columns - 1, top = 7, bottom = -1;
    while (to >= from && !line.column[from]) from++;
    while (to >= from && !line.column[to]) to--;
    int wide = to - from + 1;
    if (wide <= 0 || wide > N + 1) return false;
    for (int x = from; x <= to; x++) for (int y = 0; y < 7; y++) if (line.column[x] >> y & 1) { top = std::min(top, y); bottom = std::max(bottom, y); }
    int tall = bottom - top + 1;
    float room = wide > 13 ? N : 14;  // leave a dark edge, except when three letters need it all
    float sx = std::min(2.0f, room / wide), sy = std::min(std::min(2.0f, 12.0f / tall), sx * 1.5f);  // up to half again as tall as wide
    float left = roundf((N - wide * sx) / 2), up = roundf((N - tall * sy) / 2);
    for (int i = 0; i < PIXELS; i++) {
      float x0 = (i % N - left) / sx, x1 = x0 + 1 / sx, y0 = (i / N - up) / sy, y1 = y0 + 1 / sy, sum = 0;
      for (int x = std::max(0, (int)floorf(x0)); x < std::min(wide, (int)ceilf(x1)); x++)
        for (int y = std::max(0, (int)floorf(y0)); y < std::min(tall, (int)ceilf(y1)); y++)
          if (line.column[from + x] >> (top + y) & 1) sum += (std::min(x1, x + 1.0f) - std::max(x0, (float)x)) * (std::min(y1, y + 1.0f) - std::max(y0, (float)y));
      big[i] = sum * sx * sy;
    }
    return true;
  }
  void drawBig(const float* big, const uint8_t* c, float f) {
    for (int i = 0; i < PIXELS; i++) addPlain(i, f * big[i] * c[0] / 255, f * big[i] * c[1] / 255, f * big[i] * c[2] / 255);
  }

  float greetFade = 0, scroll = 0, textScroll = 0;
  void drawLine(const Line& line, float& moved, float dt, float f, const uint8_t* own) {
    moved += dt * 5;  // lights a second
    if (moved > line.columns + N + 4) moved = 0;
    float at = moved - N;                   // which column sits at the left edge
    int whole = (int)floorf(at);
    float part = at - whole;
    auto on = [&](int x, int y) { return x >= 0 && x < line.columns && y >= 0 && y < 7 && line.column[x] >> y & 1; };
    for (int i = 0; i < PIXELS; i++) {
      int x = i % N + whole, y = i / N - 4;
      float v = f * (on(x, y) * (1 - part) + on(x + 1, y) * part);
      if (own) addPlain(i, v * own[0] / 255, v * own[1] / 255, v * own[2] / 255);
      else add(i, 0.25f * v, 0.65f * v, v);
    }
  }

  void drawDrawing(float f) {
    for (int i = 0; i < PIXELS; i++) addPlain(i, f * drawing[i * 3] / 255, f * drawing[i * 3 + 1] / 255, f * drawing[i * 3 + 2] / 255);
  }

  void drawWaiting(double t, float f) {  // until the time is known
    float v = f * (0.15f + 0.08f * wave(t, 1.6));
    for (int i = 0; i < PIXELS; i++) if (radius[i] < 1.8f) addPlain(i, v, v, v);
  }

  // The timer that ends next: its ring drains. With company on, the eyes sit in the middle.
  void drawTimer(double t, float f) {
    int n = clocks.nextTimer(t);
    if (n >= 0) { timerPart = (float)(clocks.timerLeft(n, t) * 1000 / fmaxf(1, clocks.s.timer[n].total)); timerPaused = clocks.s.timer[n].state == Clocks::PAUSED; }
    float rest = timerPaused ? 0.45f + 0.15f * wave(t, 2) : 1;
    for (int i = 0; i < PIXELS; i++) {
      float d = radius[i], lit = clamp01((timerPart - angle[i]) * 40 + 0.5f);
      float ring = clamp01(1.3f - fabsf(d - 6.6f)) * (lit * 0.88f * rest + 0.05f), calm = 0.5f + 0.1f * wave(t, 1.05);
      float core = focusEyes ? 0 : clamp01(3 - d) * calm, hot = focusEyes ? 0 : clamp01(1.4f - d) * 0.25f * calm;
      add(i, f * hot, f * ((ring + core) * 0.55f + hot), f * (ring + core + hot));
    }
    if (!focusEyes) return;
    Look l;
    // They read along with your work, and look up at you now and then
    float step = (float)fmod(t, 4.8), line = -0.6f, up = (float)fmod(t, 27);
    for (int k = 1; k < 5; k++) line += 0.3f * ease((step - k * 0.8f) / 0.1f);
    line -= 1.2f * ease((step - 4.65f) / 0.15f);
    up = ease((up - 24) / 0.15f) * (1 - ease((up - 26.4f) / 0.15f));
    if (timerPaused) { line = 0; up = 1; }  // waiting for you
    l.x = line * (1 - up);
    l.y = 0.6f * (1 - up);
    l.happy = timerPaused ? 0 : 0.75f * up * ease((float)(fmod(t, 27) - 24.8) / 0.2f);
    l.open = (0.72f + 0.28f * up) * blinkEvery(t, 5.7f);
    paintEyes(l, f * 0.55f, 0.6f);
  }
  float timerPart = 0;
  bool timerPaused = false;

  // The end of a timer or an alarm. It goes over everything else, even while Difuse is asleep.
  // Alarms are as bright as the power allows. Timers keep to the night's brightness.
  float ringFade = 0, ringStrong = 0, wash[PIXELS][3];
  bool washed = false;
  Clocks::Ring ringer;  // what was ringing, so it can fade out
  float drawRing(double t, float dt) {  // how much of the fireworks it wants
    washed = false;
    bool on = clocks.ringing();
    if (on) { ringer = clocks.ring; if (demo) endDemo(t); }
    ringFade = clamp01(ringFade + (on ? dt / (ringer.shine > t ? 3 : 0.3f) : -dt / 0.5f));
    ringStrong = ringer.strong ? ringFade : 0;
    if (ringFade <= 0) return 0;
    cover(ringFade);
    const Ending& e = ringer.end;
    float s = (float)(t - ringer.from), c[3], f = ringFade;
    if (!(e.rgb[0] | e.rgb[1] | e.rgb[2])) memcpy(c, color, sizeof c);
    else if (e.rgb[0] == 255 && e.rgb[1] == 255 && e.rgb[2] == 255) { c[0] = 0.86f; c[1] = 1; c[2] = 0.68f; }  // white, as measured on this panel
    else { float top = fmaxf(e.rgb[0], fmaxf(e.rgb[1], e.rgb[2])); for (int k = 0; k < 3; k++) c[k] = e.rgb[k] / top; }
    if (e.style == BURSTS) return f;
    if (e.style == LOOK || (e.style == PULSE && focusEyes && !ringer.strong)) {
      float keep[3]; memcpy(keep, color, sizeof keep); memcpy(color, c, sizeof c);
      Look l;
      if (e.style == PULSE) {  // the eyes from the timer are happy for you
        float flare = sinf(fmodf(s, 1.8f) / 1.8f * (float)M_PI), size = 2 + 4.5f * flare * flare;
        for (int i = 0; i < PIXELS; i++) { float v = f * 0.3f * flare * flare * expf(-(radius[i] * radius[i]) / (size * size * 2)); add(i, 0, v * 0.55f, v); }
        l.happy = ease(s / 0.3f); l.hop = 0.6f - 1.7f * fabsf(sinf(s * 5)) * l.happy;
        sparkle(s, f * l.happy);
        paintEyes(l, f, 0.6f + 0.4f * ease(s / 0.6f));
      } else {  // they wake up, look for you, and jump when they find you
        float r = s < 1.6f ? 9 : fmodf(s - 1.6f, 4.4f);
        l.open = s < 1.6f ? 0.45f * ease((s - 0.2f) / 0.7f) + 0.55f * ease((s - 1.2f) / 0.2f) : blinkEvery(s, 3.1f);
        if (s >= 1.6f) {
          l.x = -ease(r / 0.12f) + 2 * ease((r - 0.8f) / 0.12f) - ease((r - 1.6f) / 0.12f); l.y = -0.3f * ease(r / 0.12f) * (1 - ease((r - 1.6f) / 0.12f));
          float found = ease((r - 1.75f) / 0.1f) * (1 - ease((r - 4.2f) / 0.15f));
          l.surprised = found * (1 - ease((r - 2.4f) / 0.2f)); l.happy = found * ease((r - 2.4f) / 0.2f);
          l.hop = -2.2f * fabsf(sinf((r - 1.75f) * 6)) * found;
        }
        paintEyes(l, f);
      }
      memcpy(color, keep, sizeof keep);
      return 0;
    }
    washed = true;
    float level = f;
    if (!ringer.strong) { float now = brightness + (fminf(brightness, nightBrightness) - brightness) * nightMix; level *= now * now; }
    // What each LED may add up to when all of them are on, so slow changes peak right at the power limit instead of flattening out early
    constexpr float FULL = LED_AMP_LIMIT / (AMP_PER_CHANNEL * PIXELS);
    if (e.style == SUNRISE) {
      static const float SKY[5][3] = {{1, .03f, 0}, {1, .13f, .003f}, {1, .34f, .02f}, {1, .62f, .13f}, {.95f, .88f, .42f}};
      float p = ringer.shine > ringer.dawn ? clamp01((float)((t - ringer.dawn) / (ringer.shine - ringer.dawn))) : 1, at = p * 3.999f, mix = at - (int)at;
      float strong = 0.01f + 0.99f * p * p, after = (float)(t - ringer.shine);
      if (after > 0) strong *= 0.86f + 0.14f * cosf(fmodf(after, 4) / 4 * 2 * (float)M_PI);
      float sky[3], sum = 0;
      for (int k = 0; k < 3; k++) sum += sky[k] = SKY[(int)at][k] * (1 - mix) + SKY[(int)at + 1][k] * mix;
      strong *= fminf(1, FULL / sum * (2.4f - 1.4f * p));  // only a part of the panel is lit at first
      for (int i = 0; i < PIXELS; i++) {  // it comes up from the bottom
        float x = i % N - 7.5f, y = i / N - (17.5f - 10 * p), d = sqrtf(x * x * 0.55f + y * y), glow = expf(-d / (3 + 14 * p)), v = level * strong * (glow + (1 - glow) * p * p);
        for (int k = 0; k < 3; k++) wash[i][k] = v * sky[k];
      }
      return 0;
    }
    float turn = fmodf(s / 1.15f, 1), beat;
    if (e.style == FLASH) { float p = fmodf(s, 0.62f); beat = ease(p / 0.03f) * (1 - ease((p - 0.27f) / 0.05f)); }  // 1.6 a second. More than 3 can set off seizures.
    else { beat = sinf(fmodf(s, 1.8f) / 1.8f * (float)M_PI); beat *= beat; if (e.style == PULSE) level *= fminf(1, FULL * 1.6f / (c[0] + c[1] + c[2])); }
    for (int i = 0; i < PIXELS; i++) {
      float v;
      if (e.style == FLASH) v = beat;
      else if (e.style == SWEEP) {
        float x = fabsf(i % N - 7.5f), y = fabsf(i / N - 7.5f), edge = clamp01(fmaxf(x, y) - 4.7f), behind = fmodf(turn - angle[i] + 1, 1);
        v = edge * (expf(-behind * 4.5f) + (behind > 0.97f ? (behind - 0.97f) / 0.03f : 0)) + (1 - edge) * 0.1f * beat;
      } else v = beat * (0.3f + 0.7f * expf(-(radius[i] * radius[i]) / 50));
      for (int k = 0; k < 3; k++) wash[i][k] = level * v * c[k];
    }
    return 0;
  }

  // The floodlight's color, with the strongest part at full
  void floodColor(float* c) const {
    if (flood[0] == 255 && flood[1] == 255 && flood[2] == 255) {
      // Measured from raw photos of the real panel, whose green is weaker than its numbers say: equal parts look purple.
      static const float WHITE[3][3] = {{.86f, 1, .68f}, {1, .70f, .18f}, {1, .38f, .02f}};  // cool 6500 K, soft 3000 K, candle 1900 K
      float at = clamp01(warmth / 100.0f) * 1.999f, mix = at - (int)at;
      for (int k = 0; k < 3; k++) c[k] = WHITE[(int)at][k] * (1 - mix) + WHITE[(int)at + 1][k] * mix;
      return;
    }
    float top = fmaxf(1, fmaxf(flood[0], fmaxf(flood[1], flood[2])));
    for (int k = 0; k < 3; k++) c[k] = flood[k] / top;
  }

  // Brightness, then the power limit, then whole numbers for the LEDs. The floodlight skips the first, but never the second.
  void finish(float beam, float open) {
    beam *= 1 - ringFade; open *= 1 - ringFade;
    float now = brightness + (fminf(brightness, nightBrightness) - brightness) * nightMix;
    now += (fmaxf(brightness, 0.8f) - now) * partyFade;  // New Year's is never dim
    now += (fmaxf(brightness, 0.85f) - now) * ringStrong;  // and neither is an alarm
    float scale = now * now * fmaxf(dusk, ringFade), sum = 0;
    for (auto& p : rgb) for (float& v : p) { v = clamp01(v) * scale; sum += v; }
    if (beam > 0) {
      float c[3];
      floodColor(c);
      sum = 0;
      for (auto& p : rgb) for (int k = 0; k < 3; k++) { p[k] = fminf(1, p[k] + c[k] * beam * beam); sum += p[k]; }
    }
    if (roomLit) {
      float free = brightness * brightness * dusk * open;  // night mode was settled in lightRoom
      sum = 0;
      for (int i = 0; i < PIXELS; i++) for (int k = 0; k < 3; k++) { rgb[i][k] = fminf(1, rgb[i][k] + roomLight[i][k] * free); sum += rgb[i][k]; }
    }
    if (washed) {
      sum = 0;
      for (int i = 0; i < PIXELS; i++) for (int k = 0; k < 3; k++) { rgb[i][k] = fminf(1, rgb[i][k] + wash[i][k]); sum += rgb[i][k]; }
    }
    amps = sum * AMP_PER_CHANNEL;
    float cut = amps > LED_AMP_LIMIT ? LED_AMP_LIMIT / amps : 1;
    amps *= cut;
    if ((roomLit && beam <= 0) || washed) {
      // Dim light over the whole panel falls between two levels. A fixed pattern decides which LEDs round up, so
      // slow changes switch one LED at a time instead of making the picture crawl.
      static const uint8_t ORDER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
      if (cut < 1) cut *= 0.985f;
      for (int i = 0; i < PIXELS; i++) for (int c = 0; c < 3; c++) out[i * 3 + c] = (uint8_t)fminf(255, rgb[i][c] * cut * 255 + (ORDER[i / N % 4 * 4 + i % 4] + 0.5f) / 16.5f);
      return;
    }
    if (beam > 0) {
      // With every LED on, the limit leaves only about 14 of 255 levels for white. Passing what rounding drops
      // on to the next LED keeps the color true and uses all the power there is.
      float left[3] = {};
      cut *= 0.998f;  // so the panel's own check never has to trim it again
      for (int y = 0; y < N; y++) for (int n = 0; n < N; n++) for (int c = 0; c < 3; c++) {
        int i = y * N + (y % 2 ? N - 1 - n : n);
        float v = rgb[i][c] * cut * 255 + left[c];
        out[i * 3 + c] = (uint8_t)fminf(255, v);
        left[c] = v - out[i * 3 + c];
      }
      return;
    }
    for (int i = 0; i < PIXELS; i++) for (int c = 0; c < 3; c++) out[i * 3 + c] = (uint8_t)(rgb[i][c] * cut * 255 + (cut < 1 ? 0 : 0.5f));
  }
};
