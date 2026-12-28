// Two games that run on Difuse itself, with a phone as the controller. displays.h includes this.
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
  float x = 0, w = START, way = 1, camera = 0, flash = 0, idle = 0;
  struct { float x, w, y, fall; int level; } chip = {0, 0, 0, 0, 0};

  void start() {
    height = streak = 0; over = false; w = START; camera = flash = idle = 0; chip.w = 0;
    rows[0] = {(N - START) / 2, START};
    way = 1; x = -w / 2;
  }
  float speed() const { return fminf(23, 8 + 0.5f * height); }  // lights a second
  void tap() {
    if (over) return;
    idle = 0;
    const Row& under = rows[height % KEEP];
    float at = x - way * speed() * 0.05f;  // where it was when the finger decided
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
    way = -way;
    x = way > 0 ? -w / 2 : N - w / 2;
  }
  void step(float dt) {
    camera += (fmaxf(0, height - 4) - camera) * (1 - expf(-dt * 9));
    flash = fmaxf(0, flash - dt * 3);
    chip.fall += dt * 45; chip.y += chip.fall * dt;
    if (over) return;
    x += way * speed() * dt;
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
