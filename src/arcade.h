// The games that run on Difuse itself, with a phone as the controller. displays.h includes this.
#pragma once
#include <algorithm>
#include <math.h>
#include <stdint.h>
#include <string.h>

// Light for a box with soft edges, so things can sit between LEDs
inline void lightBox(float (*rgb)[3], float x0, float y0, float x1, float y1, const float* c, float f) {
  for (int y = std::max(0, (int)floorf(y0)); y < std::min(N, (int)ceilf(y1)); y++)
    for (int x = std::max(0, (int)floorf(x0)); x < std::min(N, (int)ceilf(x1)); x++) {
      float v = f * clamp01(std::min(x1, x + 1.0f) - std::max(x0, (float)x)) * clamp01(std::min(y1, y + 1.0f) - std::max(y0, (float)y));
      for (int k = 0; k < 3; k++) rgb[y * N + x][k] += v * c[k];
    }
}

// A block slides over the tower, and a tap drops it. Whatever hangs over the edge falls off.
struct Stacker {
  static constexpr int KEEP = 10;
  static constexpr float START = 9, TALL = 2;
  struct Row { float x, w; } rows[KEEP];
  int height = 0, streak = 0;
  bool over = false;
  float x = 0, w = START, way = 1, camera = 0, flash = 0, idle = 0, sliding = 0;
  struct { float x, w, y, fall; int level; } chip = {0, 0, 0, 0, 0};

  void start() {
    height = streak = 0; over = false; w = START; camera = flash = idle = sliding = 0; chip.w = 0;
    rows[0] = {(N - START) / 2, START};
    way = 1; x = -w / 2;
  }
  float speed() const { return fminf(23, 8 + 0.5f * height); }  // lights a second
  // late: how long ago the finger went down, since a tap needs time to get here. The block drops where it was back then.
  void tap(float late = 0) {
    if (over) return;
    idle = 0;
    const Row& under = rows[height % KEEP];
    float at = x - way * speed() * fminf(sliding, fmaxf(0, fminf(0.4f, late)) + 0.05f);  // and a little for the finger itself
    if (at < -w / 2) at = -w - at;                    // it had just turned around
    if (at > N - w / 2) at = 2 * N - w - at;
    if (fabsf(at - under.x) < 0.6f) {      // close enough to count as perfect
      at = under.x; flash = 1;
      if (++streak % 3 == 0 && w < START) { w = fminf(START, w + 1); at = fmaxf(0, fminf(N - w, at - 0.5f)); }  // three in a row earns some width back
    } else {
      streak = 0;
      float left = fmaxf(at, under.x), right = fminf(at + w, under.x + under.w);
      if (right - left < 0.6f) { chip = {at, w, 0, 0, height + 1}; over = true; return; }
      chip = {at < left ? at : right, w - (right - left), 0, 0, height + 1};
      at = left; w = right - left;
    }
    height++;
    rows[height % KEEP] = {at, w};
    way = -way; sliding = 0;
    x = way > 0 ? -w / 2 : N - w / 2;
  }
  void step(float dt) {
    camera += (fmaxf(0, height - 4) - camera) * (1 - expf(-dt * 9));
    flash = fmaxf(0, flash - dt * 3);
    chip.fall += dt * 45; chip.y += chip.fall * dt;
    if (over) return;
    x += way * speed() * dt; sliding += dt;
    if (x < -w / 2) { x = -w / 2; way = 1; }
    if (x > N - w / 2) { x = N - w / 2; way = -1; }
    if ((idle += dt) > 45) over = true;
  }
  static void paint(int level, float* c) {  // the color drifts as the tower grows
    float h = level * 0.075f + 0.55f;
    for (int k = 0; k < 3; k++) { float v = 0.5f + 0.5f * cosf(2 * (float)M_PI * (h - k / 3.0f)); c[k] = v * v * (level % 2 ? 1 : 0.62f); }
  }
  void draw(float (*rgb)[3], float f) const {
    float c[3];
    auto row = [&](int level, float left, float wide, float down, float bright) {
      float y = N - (level + 1 - camera) * TALL + down;
      paint(level, c);
      if (level == height && flash > 0) for (float& v : c) v += flash * 0.7f;
      lightBox(rgb, left, y, left + wide, y + TALL, c, f * bright);
    };
    for (int k = std::max(0, height - KEEP + 1); k <= height; k++) row(k, rows[k % KEEP].x, rows[k % KEEP].w, 0, 0.8f);
    if (!over) row(height + 1, x, w, 0, 1);
    if (chip.w > 0 && chip.y < 24) row(chip.level, chip.x, chip.w, chip.y, 0.7f);
  }
};

// Falling blocks: fill a row to clear it
struct Blocks {
  static constexpr int WIDE = 8, DEEP = 12, LEVEL = 6;  // LEVEL: lines until it speeds up
  static constexpr float CELL = (float)N / DEEP;             // squares bigger than one LED, or the diffuser blurs them together
  uint8_t cell[DEEP][WIDE];  // 0 is empty, or 1 to 7
  uint8_t bag[7];
  int bagged = 0, kind = 0, after = 0, turn = 0, x = 0, y = 0, lines = 0, resets = 0;
  bool over = false;
  float fall = 0, ground = 0, clearing = 0, showX = 0, showY = 0, ended = 0;
  uint32_t dice = 1;

  uint32_t roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice >> 8; }
  int draw7() {  // all seven once, in a random order, then again
    if (!bagged) { for (int i = 0; i < 7; i++) bag[i] = i; for (int i = 6; i > 0; i--) std::swap(bag[i], bag[roll() % (i + 1)]); bagged = 7; }
    return bag[--bagged];
  }
  static void spot(int kind, int turn, int k, int& px, int& py) {
    static const uint8_t SHAPES[7][4][2] = {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}, {{0, 0}, {1, 0}, {0, 1}, {1, 1}}, {{1, 0}, {0, 1}, {1, 1}, {2, 1}}, {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
                                            {{0, 0}, {1, 0}, {1, 1}, {2, 1}}, {{0, 0}, {0, 1}, {1, 1}, {2, 1}}, {{2, 0}, {0, 1}, {1, 1}, {2, 1}}};
    int size = kind == 0 ? 4 : kind == 1 ? 2 : 3;
    px = SHAPES[kind][k][0]; py = SHAPES[kind][k][1];
    for (int i = 0; i < turn; i++) { int old = px; px = size - 1 - py; py = old; }
  }
  bool fits(int t, int atX, int atY) const {
    for (int k = 0; k < 4; k++) {
      int px, py; spot(kind, t, k, px, py); px += atX; py += atY;
      if (px < 0 || px >= WIDE || py >= DEEP || (py >= 0 && cell[py][px])) return false;
    }
    return true;
  }
  void spawn() {
    kind = after; after = draw7(); turn = 0; x = kind == 1 ? WIDE / 2 - 1 : (WIDE - 3) / 2; y = kind == 0 ? -1 : 0; fall = ground = 0; resets = 0;
    showX = x; showY = y - 1;
    if (!fits(turn, x, y)) over = true;
  }
  void start(uint32_t seed) {
    dice = seed | 1; memset(cell, 0, sizeof cell); bagged = lines = 0; over = false; clearing = ended = 0;
    after = draw7(); spawn();
  }
  void place() {
    for (int k = 0; k < 4; k++) { int px, py; spot(kind, turn, k, px, py); px += x; py += y; if (py < 0) { over = true; continue; } cell[py][px] = kind + 1; }
    int full = 0;
    for (int r = 0; r < DEEP; r++) full += isFull(r);
    if (over) return;
    if (full) { lines += full; clearing = 0.3f; } else spawn();
  }
  bool isFull(int r) const { for (int c = 0; c < WIDE; c++) if (!cell[r][c]) return false; return true; }
  void collapse() {
    for (int r = DEEP - 1, to = DEEP - 1; to >= 0; r--) {
      if (r >= 0 && isFull(r)) continue;
      if (r >= 0) memmove(cell[to], cell[r], WIDE); else memset(cell[to], 0, WIDE);
      to--;
    }
  }
  // 0 left, 1 right, 2 turn, 3 drop, 4 down one
  void move(int m) {
    if (over || clearing > 0) return;
    bool moved = false;
    if (m == 0 && fits(turn, x - 1, y)) { x--; moved = true; }
    if (m == 1 && fits(turn, x + 1, y)) { x++; moved = true; }
    if (m == 2) {  // next to a wall or a block, it nudges over to make the turn
      static const int NUDGE[7][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {-2, 0}, {2, 0}, {0, -2}};
      for (auto& n : NUDGE) if (fits((turn + 1) % 4, x + n[0], y + n[1])) { turn = (turn + 1) % 4; x += n[0]; y += n[1]; moved = true; break; }
    }
    if (m == 4 && fits(turn, x, y + 1)) { y++; fall = 0; }
    if (m == 3) { while (fits(turn, x, y + 1)) y++; place(); return; }
    if (moved && resets++ < 12) ground = 0;  // a little longer to slide it into place, but not forever
  }
  float pace() const { return fmaxf(0.07f, 0.75f * powf(0.8f, lines / LEVEL)); }  // seconds a row
  void step(float dt) {
    if (over) { ended += dt; return; }
    if (clearing > 0) { if ((clearing -= dt) <= 0) { collapse(); spawn(); } return; }
    if (!fits(turn, x, y + 1)) { fall = 0; if ((ground += dt) > 0.5f) place(); }
    else for (fall += dt / pace(); fall >= 1 && fits(turn, x, y + 1); fall--) y++;
    float quick = 1 - expf(-dt * 30);
    showX += (x - showX) * quick; showY += (y - showY) * quick;
  }
  void draw(float (*rgb)[3], float f) const {
    static const float COLORS[7][3] = {{.02f, .55f, .75f}, {.95f, .55f, 0}, {.5f, .03f, .9f}, {.05f, .75f, .08f}, {.95f, .03f, .04f}, {.03f, .14f, 1}, {1, .22f, .01f}};
    static const float WALL[3] = {.03f, .05f, .08f}, WHITE[3] = {1, 1, 1}, BAR[3] = {.05f, .4f, .7f};
    static const float EDGE = WIDE * CELL;
    auto square = [&](float cx, float cy, const float* c, float bright) { lightBox(rgb, cx * CELL, cy * CELL, (cx + 1) * CELL, (cy + 1) * CELL, c, f * bright); };
    lightBox(rgb, EDGE + 0.1f, 0, EDGE + 1.1f, N, WALL, f);
    float grey = clamp01(ended * 1.2f) * DEEP;  // the end: it fades to grey from the bottom up
    for (int r = 0; r < DEEP; r++) {
      bool full = clearing > 0 && isFull(r);
      for (int c = 0; c < WIDE; c++) if (cell[r][c]) {
        if (DEEP - 1 - r < grey) square(c, r, WHITE, 0.07f);
        else if (full) square(c, r, WHITE, clamp01(clearing / 0.3f));
        else square(c, r, COLORS[cell[r][c] - 1], 0.5f);
      }
    }
    if (over) return;
    if (clearing <= 0) {
      int land = y;
      while (fits(turn, x, land + 1)) land++;
      for (int k = 0; k < 4; k++) {
        int px, py; spot(kind, turn, k, px, py);
        if (land - y > 1) square(x + px, land + py, COLORS[kind], 0.1f);  // where it would land
        square(showX + px, showY + py, COLORS[kind], 1);
      }
    }
    for (int k = 0; k < 4; k++) {  // the next one, on its side
      int px, py; spot(after, after == 1 ? 0 : 1, k, px, py);
      float nx = N - 3 + px - (after == 0 ? 1 : after == 1 ? -0.5f : 0.5f);
      lightBox(rgb, nx, 1 + py, nx + 1, 2 + py, COLORS[after], f * 0.5f);
    }
    lightBox(rgb, N - 2, N - 7.0f * (lines % LEVEL) / LEVEL, N - 1, N, BAR, f * 0.6f);  // how close the next speed is
  }
};

// Three cups, one ball. It hides under one, they swap places, and you say where it went. Faster every round.
struct Cups {
  enum Part { SHOW, COVER, SWAP, PICK, REVEAL };
  Part part = SHOW;
  int wins = 0, ball = 1, swaps = 0, a = 0, b = 1, picked = -1;   // ball, a, b and picked are places: 0 left, 1 middle, 2 right
  bool over = false, feint = false, aFront = true;
  float at = 0, lift[3] = {}, idle = 0;
  uint32_t dice = 1;

  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8 & 0xffff) / 65536.0f; }
  static float spot(int k) { return 2.65f + 5.35f * k; }
  float swapTime() const { return fmaxf(0.19f, 0.72f * powf(0.89f, wins)); }
  void begin(Part p) { part = p; at = 0; }
  void start(uint32_t seed) { dice = seed | 1; wins = 0; over = false; picked = -1; idle = 0; ball = (int)(roll() * 3); for (float& l : lift) l = 0; begin(SHOW); }
  void nextSwap() {
    int skip = (int)(roll() * 3);
    a = skip == 0 ? 1 : 0; b = skip == 2 ? 1 : 2;
    if (roll() < 0.5f) std::swap(a, b);
    feint = wins >= 4 && roll() < 0.2f;                       // they start to swap, then change their minds
    begin(SWAP);
  }
  void pick(int k) { if (part == PICK && k >= 0 && k < 3) { picked = k; idle = 0; begin(REVEAL); } }
  void step(float dt) {
    at += dt;
    bool up[3] = {};
    if (part == SHOW) { up[ball] = at > 0.25f && at < 1.35f; if (at > 1.75f) begin(COVER); }
    else if (part == COVER) { if (at > 0.15f) { swaps = std::min(15, 3 + wins * 4 / 5); nextSwap(); } }
    else if (part == SWAP) {
      if (at >= swapTime()) {
        if (!feint) { if (ball == a) ball = b; else if (ball == b) ball = a; }
        if (--swaps > 0) nextSwap(); else begin(PICK);
      }
    } else if (part == PICK) { if ((idle += dt) > 45) over = true; }
    else if (part == REVEAL) {
      bool right = picked == ball;
      up[picked] = true;
      if (!right && at > 0.9f) up[ball] = true;
      if (right && at > 1.5f) { wins++; picked = -1; begin(SHOW); at = 0.3f; }
      if (!right && at > 2.4f) over = true;
    }
    for (int k = 0; k < 3; k++) lift[k] += ((up[k] || (over && (k == ball || k == picked)) ? 1 : 0) - lift[k]) * (1 - expf(-dt * 13));
  }
  void draw(float (*rgb)[3], float f) const {
    static const float BALL[3] = {1, 0.62f, 0.05f}, TABLE[3] = {0.02f, 0.05f, 0.03f};
    lightBox(rgb, 0, 14, N, N, TABLE, f);
    bool showBall = part == SHOW || part == REVEAL || over;
    float bright = part == REVEAL && picked == ball ? 1.0f : 0.85f;
    if (showBall) circle(rgb, spot(ball), 12.4f, 1.45f, BALL, f * bright * clamp01(lift[ball] * 1.6f));
    float p = part == SWAP ? at / swapTime() : 0, go = feint ? 0.42f * sinf(clamp01(p) * (float)M_PI) : ease(p), arc = sinf((feint ? go * 0.5f : go) * (float)M_PI);
    // the one behind first, so the one in front covers it
    int order[3] = {b, 3 - a - b, a};
    for (int n = 0; n < 3; n++) {
      int k = part == SWAP ? order[n] : n;
      float x = spot(k), y = 6.6f, light = 1;
      if (part == SWAP && k == a) { x += (spot(b) - spot(a)) * go; y += 1.1f * arc; light = 1 + 0.25f * arc; }
      if (part == SWAP && k == b) { x += (spot(a) - spot(b)) * go; y -= 2.6f * arc; light = 1 - 0.62f * arc; }
      cup(rgb, x, y - 4.9f * lift[k], light, f);
    }
  }
  static void circle(float (*rgb)[3], float cx, float cy, float r, const float* c, float f) {
    for (int i = 0; i < N * N; i++) { float v = f * clamp01(r + 0.5f - hypotf(i % N - cx + 0.5f, i / N - cy + 0.5f)); if (v > 0) for (int k = 0; k < 3; k++) rgb[i][k] += (c[k] - rgb[i][k]) * v; }
  }
  static void cup(float (*rgb)[3], float cx, float top, float light, float f) {
    static const float RED[3] = {0.85f, 0.05f, 0.03f}, RIM[3] = {0.95f, 0.42f, 0.22f};
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
      float down = (y + 0.5f - top) / 7.2f, half = 1.35f + 0.8f * clamp01(down);                       // narrow at the top: it's upside down
      float v = f * clamp01(half + 0.5f - fabsf(x + 0.5f - cx)) * clamp01(y + 1 - top) * clamp01(top + 7.2f - y);
      if (v <= 0) continue;
      const float* c = down > 0.80f ? RIM : RED;
      float shine = 0.42f * light * (1.15f - 0.35f * (x + 0.5f - cx) / half);
      float* q = rgb[y * N + x];
      for (int k = 0; k < 3; k++) q[k] += (c[k] * shine - q[k]) * v;
    }
  }
};

// Giant eyes that shoot back. The ship fires by itself, and shots only hurt an open eye. displays.h paints the boss.
struct Boss {
  enum Part { ENTER, SHUT, AIM, FIRE, STARE, DYING };
  enum Attack { BEAM = 1, FAN = 2, RAIN = 4, WALL = 8 };
  struct Kind { uint8_t eyes; int health; float shut, roam; uint8_t attacks; };   // eyes is an EyeKind
  static constexpr int KINDS = 6, LIVES = 3, SHOTS = 8, BITS = 28;
  static const Kind& kindOf(int n) {
    static const Kind ALL[KINDS] = {{3, 14, 1.3f, 0.5f, BEAM | FAN}, {5, 16, 2.0f, 0.3f, RAIN}, {1, 19, 1.0f, 0.7f, FAN | WALL}, {2, 21, 0.9f, 1.5f, BEAM | RAIN}, {0, 24, 0.9f, 0.8f, BEAM | WALL}, {4, 28, 0.7f, 1.2f, BEAM | FAN | RAIN | WALL}};
    return ALL[n % KINDS];
  }
  Part part = ENTER;
  int beaten = 0, lives = LIVES, health = 1, attack = BEAM, volley = 0;
  bool over = false;
  float at = 0, x = 7.5f, wantX = 7.5f, bossX = 7.5f, bossY = -4, open = 0, beamX = 7.5f, hurt = 0, safe = 0, reload = 0, roam = 0, idle = 0, boom = 0, spit = 0;
  struct Bit { float x, y, vx, vy; } shots[SHOTS] = {}, bits[BITS] = {};       // y below -50 is an empty place
  uint32_t dice = 1;

  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8 & 0xffff) / 65536.0f; }
  float pace() const { return fminf(2.6f, 1 + 0.09f * beaten) * (health * 2 <= kindOf(beaten).health ? 1.22f : 1); }  // a little faster every boss, and angrier at half health
  void begin(Part p) { part = p; at = 0; }
  void start(uint32_t seed) {
    dice = seed | 1; beaten = 0; lives = LIVES; over = false; x = wantX = 7.5f; safe = idle = boom = 0; reload = 0.5f;
    for (auto& s : shots) s.y = -99;
    arrive();
  }
  void arrive() { for (auto& b : bits) b.y = -99; health = kindOf(beaten).health + 3 * (beaten / KINDS); bossX = 7.5f; bossY = -4; open = 0; hurt = 0; roam = 0; begin(ENTER); }
  void steer(float to) { wantX = fmaxf(0.8f, fminf(14.2f, to)); idle = 0; }
  void spawn(float px, float py, float vx, float vy) { for (auto& b : bits) if (b.y < -50) { b = {px, py, vx, vy}; return; } }
  float drop() const { return 7.2f * sqrtf(pace()); }                            // how fast its shots fall
  bool beamOn() const { return part == FIRE && attack == BEAM; }
  float reach() const { return kindOf(beaten).eyes == 3 ? 3.2f : 4.2f; }        // half as wide as the boss
  void choose() { int m = kindOf(beaten).attacks; do attack = 1 << (int)(roll() * 4); while (!(m & attack)); }
  void step(float dt) {
    at += dt; boom += dt; hurt = fmaxf(0, hurt - dt * 5); safe = fmaxf(0, safe - dt);
    if (over) return;
    if ((idle += dt) > 45) { over = true; return; }
    x += (wantX - x) * (1 - expf(-dt * 22));
    const Kind& k = kindOf(beaten);
    float quick = dt * pace(), wide = 0;
    if (part == ENTER) { bossY += (4.6f - bossY) * (1 - expf(-dt * 3)); if (at > 1.5f) begin(SHUT); }
    else if (part == DYING) { if (at > 1.9f) { beaten++; if (beaten % 2 == 0) lives = std::min(LIVES, lives + 1); arrive(); } }
    else {
      if (!beamOn() && !(part == AIM && attack == BEAM)) roam += quick * k.roam;
      bossX += (7.5f + (7.2f - reach()) * sinf(roam * 1.3f) - bossX) * (1 - expf(-dt * 4));
      wide = part == SHUT ? 0 : 1;
      if (part == SHUT && at > k.shut / pace()) { choose(); begin(AIM); }
      else if (part == AIM) { if (at < 0.5f / pace()) beamX = x; if (at > 0.95f / pace()) { volley = 0; spit = 0; begin(FIRE); } }   // the beam stops following you just before it fires
      else if (part == FIRE) {
        spit -= quick;
        if (attack == FAN && spit <= 0 && volley < 2) { for (int n = -1; n <= 1; n++) spawn(bossX, bossY + 2, (x - bossX) * drop() / (12 - bossY) + n * 3.8f, drop()); volley++; spit = 0.7f; }
        if (attack == RAIN && spit <= 0 && volley < 9) { spawn(volley % 3 == 1 ? x : 1 + 14 * roll(), bossY + 1, 0, 0.85f * drop()); volley++; spit = 0.24f; }
        if (attack == WALL && spit <= 0 && volley < 1) { float gap = 2.6f + 10.8f * roll(); if (fabsf(gap - x) < 3.5f) gap = x > 7.5f ? x - 5 : x + 5; for (float p = 0.3f; p < 16; p += 1.4f) if (fabsf(p - gap) > 2.5f) spawn(p, bossY + 1, 0, 0.72f * drop()); volley++; }
        if (at > (attack == RAIN ? 2.3f : attack == BEAM ? 0.65f : 1.3f) / pace()) begin(STARE);
      } else if (part == STARE && at > 1.0f / pace()) begin(SHUT);
      if ((reload -= dt) <= 0) { reload = 0.27f; for (auto& s : shots) if (s.y < -50) { s = {x, 13, 0, -15}; break; } }
    }
    open += (wide - open) * (1 - expf(-dt * 16));
    for (auto& s : shots) if (s.y > -50) {
      s.y += s.vy * dt; s.x += s.vx * dt;
      if (s.vy < 0 && part != ENTER && part != DYING && s.y < bossY + 1.8f && fabsf(s.x - bossX) < reach()) {
        if (open > 0.55f) { s.y = -99; hurt = 1; if (--health <= 0) { begin(DYING); boom = 0; for (auto& b : bits) b.y = -99; } }
        else { s.vy = 9; s.vx = (s.x - bossX) * 2.5f + 2; }                    // bounces off the lid
      }
      if (s.y < -2 || s.y > 17) s.y = -99;
    }
    bool hit = beamOn() && at > 0.06f && fabsf(x - beamX) < 1.75f;
    for (auto& b : bits) if (b.y > -50) {
      b.x += b.vx * dt; b.y += b.vy * dt;
      if (fabsf(b.x - x) < 1.15f && fabsf(b.y - 14) < 0.8f && safe <= 0 && part != DYING) { hit = true; b.y = -99; }
      if (b.y > 17 || b.x < -2 || b.x > 18) b.y = -99;
    }
    if (hit && safe <= 0 && part != DYING) { safe = 1.6f; boom = 0; if (--lives <= 0) { over = true; } }
  }
};
