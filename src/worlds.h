// Two little worlds that carry on by themselves. displays.h includes this.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

inline float grain(int x, int y) {  // the same rough texture every time, 0 to 1
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
// How light it is outside, 0 to 1, and how much of a sunset or sunrise there is. sun runs 0 to 1 by day, 1 to 2 by night.
inline void outside(float sun, float& day, float& glow) {
  float edge = fminf(fabsf(sun), fminf(fabsf(sun - 1), fabsf(sun - 2)));  // how far from a sunrise or sunset
  day = sun < 1 ? clamp01(0.35f + edge * 9) : clamp01(0.35f - edge * 9);
  glow = clamp01(1 - edge * 11);
}

// Ant farm. The ants dig one new spot every 10 minutes or so, whether or not anyone is watching. Once there are a lot
// of tunnels, the oldest ones cave in, so it never stops changing.
struct Ants {
  static constexpr int DEEP = 16, CREW = 7, MOST = 88;
  static constexpr float DIG_EVERY = 540;
  uint8_t age[DEEP][N] = {};  // 0 is dirt. Tunnels count up from 1, oldest first.
  int count = 0;
  uint32_t dice = 12345;
  float digIn = 60;
  bool changed = false;       // worth saving
  enum Job { WANDER, DIG, HAUL };
  enum Load { NOTHING, SOIL, FOOD };
  struct Ant { int x, y, fromX, fromY, toX, toY, siteX, siteY; float go, wait, pace; uint8_t job, load, far[DEEP + 1][N]; } crew[CREW];

  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }
  bool open(int x, int y) const { return x >= 0 && x < N && y >= -1 && y < DEEP && (y == -1 || age[y][x]); }  // y -1 is above ground, just out of sight
  bool dug(int x, int y) const { return x >= 0 && x < N && y >= 0 && y < DEEP && age[y][x]; }
  int beside(int x, int y) const { return dug(x - 1, y) + dug(x + 1, y) + dug(x, y - 1) + dug(x, y + 1); }

  void dig(int x, int y) {
    uint8_t newest = 0;
    for (auto& r : age) for (uint8_t a : r) if (a > newest) newest = a;
    if (newest >= 250) {  // renumber, keeping the order
      for (auto& r : age) for (uint8_t& a : r) if (a) a = a > 150 ? a - 150 : 1;
      newest -= 150;
    }
    age[y][x] = newest + 1; count++; changed = true;
    if (count > MOST) fillOne();
  }
  // Can everyone still get everywhere?
  bool joined() const {
    bool seen[DEEP][N] = {};
    uint8_t line[DEEP * N]; int head = 0, tail = 0;
    for (int x = 0; x < N; x++) if (age[0][x]) { seen[0][x] = true; line[tail++] = x; }
    while (head < tail) {
      int x = line[head] % N, y = line[head] / N; head++;
      static const int WAY[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (auto& w : WAY) { int nx = x + w[0], ny = y + w[1]; if (dug(nx, ny) && !seen[ny][nx]) { seen[ny][nx] = true; line[tail++] = ny * N + nx; } }
    }
    return tail == count;
  }
  void fillOne() {  // the oldest tunnel caves in, unless someone is there or it would cut others off
    int past = 0;
    while (true) {
      int bx = -1, by = -1;
      for (int y = 1; y < DEEP; y++) for (int x = 0; x < N; x++) if (age[y][x] > past && (bx < 0 || age[y][x] < age[by][bx])) { bx = x; by = y; }
      if (bx < 0) return;
      uint8_t was = age[by][bx];
      bool busy = false;
      for (auto& a : crew) busy |= (a.x == bx && a.y == by) || (a.fromX == bx && a.fromY == by) || (a.toX == bx && a.toY == by);
      age[by][bx] = 0; count--;
      if (!busy && joined()) return;
      age[by][bx] = was; count++; past = was;
    }
  }
  // Picks where to dig next: mostly straight on, sideways and down, with room between tunnels, and a wider room now and then
  bool site(int& sx, int& sy, int& fx, int& fy) {
    static const int WAY[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    float total = 0;
    bool wide = roll() < 0.13f;
    for (int y = 0; y < DEEP; y++) for (int x = 0; x < N; x++) if (age[y][x]) for (auto& w : WAY) {
      int nx = x + w[0], ny = y + w[1];
      if (nx < 0 || nx >= N || ny < 1 || ny >= DEEP || age[ny][nx]) continue;
      int near = beside(nx, ny), corners = dug(nx - 1, ny - 1) + dug(nx + 1, ny - 1) + dug(nx - 1, ny + 1) + dug(nx + 1, ny + 1);
      if (wide ? near > 2 : near != 1 || corners > 1) continue;
      float v = (w[1] == 0 ? 1.7f : w[1] > 0 ? 1 : 0.25f) * (dug(x - w[0], y - w[1]) ? 2.6f : 1) * (1 + 0.07f * ny) * (nx == 0 || nx == N - 1 ? 0.35f : 1) * (corners ? 0.5f : 1);
      total += v;
      if (roll() * total < v) { sx = nx; sy = ny; fx = x; fy = y; }
    }
    return total > 0;
  }
  void digNow(int spots) { int sx, sy, fx, fy; while (spots-- > 0 && site(sx, sy, fx, fy)) dig(sx, sy); }  // while nobody was looking
  void found(uint32_t seed) {  // a new farm
    dice = seed | 1; memset(age, 0, sizeof age); count = 0;
    int x = 4 + (int)(roll() * 3), x2 = 10 + (int)(roll() * 3);
    settle();
    for (int y = 0; y < 5; y++) dig(x, y);
    for (int y = 0; y < 3; y++) dig(x2, y);
    digNow(24);
  }
  void settle() {  // everyone comes in from the top
    count = 0;
    for (auto& r : age) for (uint8_t a : r) count += a > 0;
    for (int n = 0; n < CREW; n++) {
      Ant& a = crew[n];
      a = {}; a.x = a.fromX = a.toX = 1 + n * 2; a.y = a.fromY = a.toY = -1; a.go = 1; a.wait = n * 0.4f; a.pace = 1.5f + 0.9f * roll();
      route(a);
    }
  }
  void route(Ant& a) {  // steps from everywhere to where this ant is going
    memset(a.far, 255, sizeof a.far);
    uint8_t line[(DEEP + 1) * N]; int head = 0, tail = 0;
    a.far[a.toY + 1][a.toX] = 0; line[tail++] = (a.toY + 1) * N + a.toX;
    while (head < tail) {
      int x = line[head] % N, y = line[head] / N - 1; head++;
      static const int WAY[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (auto& w : WAY) { int nx = x + w[0], ny = y + w[1]; if (open(nx, ny) && a.far[ny + 1][nx] == 255) { a.far[ny + 1][nx] = a.far[y + 1][x] + 1; line[tail++] = (ny + 1) * N + nx; } }
    }
  }
  void send(Ant& a, int x, int y, Job job) { a.toX = x; a.toY = y; a.job = job; route(a); }
  void anywhere(Ant& a, int from) {  // a random spot in the tunnels, at least this deep
    for (int k = 0; k < 60; k++) { int x = (int)(roll() * N) % N, y = from + (int)(roll() * (DEEP - from)); if (y < DEEP && age[y][x]) { send(a, x, y, WANDER); return; } }
    send(a, (int)(roll() * N) % N, -1, WANDER);
  }
  void arrive(Ant& a) {
    if (a.job == DIG) {
      if (!age[a.siteY][a.siteX]) { dig(a.siteX, a.siteY); a.load = SOIL; }
      send(a, (int)(roll() * N) % N, -1, HAUL);
      a.wait = 0.2f;
      return;
    }
    a.wait = 0.2f + 1.6f * roll();
    if (a.y == -1) a.load = roll() < 0.45f ? FOOD : NOTHING; else a.load = NOTHING;
    bool digging = false;
    for (auto& o : crew) digging |= o.job == DIG;
    int fx = 0, fy = 0;
    if (digIn <= 0 && !digging && a.load == NOTHING && site(a.siteX, a.siteY, fx, fy)) { digIn = DIG_EVERY * (0.6f + 0.8f * roll()); send(a, fx, fy, DIG); a.wait = 0.2f; }
    else if (a.y >= 0 && roll() < 0.15f) send(a, (int)(roll() * N) % N, -1, WANDER);
    else anywhere(a, a.load == FOOD ? 5 : 0);
  }
  void step(float dt) {
    digIn -= dt;
    for (auto& a : crew) {
      if (a.go < 1) { a.go += dt * a.pace; continue; }
      if (a.x == a.toX && a.y == a.toY) {
        if (a.wait <= 0) a.wait = a.job == DIG ? 2.5f : 0.01f;  // digging takes a moment
        if ((a.wait -= dt) <= 0) arrive(a);
        continue;
      }
      int best = a.far[a.y + 1][a.x], bx = a.x, by = a.y;
      static const int WAY[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
      for (auto& w : WAY) { int nx = a.x + w[0], ny = a.y + w[1]; if (open(nx, ny) && a.far[ny + 1][nx] < best) { best = a.far[ny + 1][nx]; bx = nx; by = ny; } }
      if (bx == a.x && by == a.y) { a.toX = a.x; a.toY = a.y; a.job = WANDER; continue; }  // the way is gone, so think again
      a.fromX = a.x; a.fromY = a.y; a.x = bx; a.y = by; a.go = 0;
    }
  }
  void draw(float (*rgb)[3], float f, double t) const {
    for (int i = 0; i < PIXELS; i++) {
      int x = i % N, y = i / N;
      float g = 0.82f + 0.36f * grain(x, y);
      if (age[y][x]) { rgb[i][0] += f * 0.006f; rgb[i][1] += f * 0.003f; rgb[i][2] += f * 0.001f; }
      else { rgb[i][0] += f * 0.25f * g; rgb[i][1] += f * 0.155f * g; rgb[i][2] += f * 0.062f * g; }  // beige sand
    }
    for (auto& a : crew) {
      float p = a.go < 1 ? a.go : 1, x = a.fromX + (a.x - a.fromX) * p, y = a.fromY + (a.y - a.fromY) * p;
      bool work = a.job == DIG && a.x == a.toX && a.y == a.toY && a.go >= 1;
      if (work) { x += 0.3f * sinf((float)fmod(t * 14, 2 * M_PI)) + 0.25f * (a.siteX - a.x); y += 0.25f * (a.siteY - a.y); }
      speck(rgb, x, y, 0.58f, 0.002f, 0.001f, f);  // dark red
      if (a.load == FOOD) speck(rgb, x, y - 0.6f, 0.05f, 0.5f, 0.02f, f * 0.5f);
      if (a.load == SOIL) speck(rgb, x, y - 0.6f, 0.5f, 0.32f, 0.13f, f * 0.6f);
    }
  }
  static void speck(float (*rgb)[3], float x, float y, float r, float g, float b, float f) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
      int px = ix + i, py = iy + j;
      if (px < 0 || px >= N || py < 0 || py >= N) continue;
      float w = f * (i ? fx : 1 - fx) * (j ? fy : 1 - fy), *c = rgb[py * N + px];
      c[0] += r * w; c[1] += g * w; c[2] += b * w;
    }
  }
};

// City at night. Windows follow the real time of day, one at a time, and a train goes by.
struct City {
  struct Block { int x, wide, top; };
  static constexpr int NEARBY = 4, TRACK = 13;
  float lit[N][N] = {}, want[N][N] = {};
  float changeIn = 0, trainAt = -30;
  bool built = false;
  uint32_t dice = 777;
  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }
  static const Block* blocks() { static const Block B[NEARBY] = {{0, 4, 6}, {5, 3, 3}, {8, 5, 8}, {13, 3, 5}}; return B; }
  static bool window(int x, int y) {  // every other light, so they stay apart behind the diffuser
    for (int n = 0; n < NEARBY; n++) { const Block& b = blocks()[n]; if (x >= b.x && x < b.x + b.wide) return y > b.top && y < TRACK - 1 && (y - b.top) % 2 == 1 && (x - b.x) % 2 == (b.wide == 4 ? (y / 2) % 2 : 0); }
    return false;
  }
  static float busy(float hour) {  // the share of windows that are on
    static const float AT[13] = {.34f, .12f, .07f, .30f, .28f, .14f, .12f, .14f, .32f, .72f, .80f, .62f, .34f};  // every 2 hours from midnight
    float h = hour / 2; int i = (int)h; if (i < 0) i = 0; if (i > 11) i = 11;
    return AT[i] + (AT[i + 1] - AT[i]) * (h - i);
  }
  void step(float dt, float hour) {
    if (!built) {
      for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) lit[y][x] = want[y][x] = window(x, y) && roll() < busy(hour);
      built = true;
    }
    if ((changeIn -= dt) <= 0) {  // someone comes home, or goes to bed
      changeIn = 0.5f + 1.8f * roll();
      for (int k = 0; k < 40; k++) { int x = (int)(roll() * N) % N, y = (int)(roll() * N) % N; if (window(x, y)) { want[y][x] = roll() < busy(hour); break; } }
    }
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) lit[y][x] += (want[y][x] - lit[y][x]) * clamp01(dt * 6);
    if ((trainAt += dt * 10) > 40) trainAt = -110 - 200 * roll();  // lights past the left edge. The wait is 11 to 31 seconds.
  }
  void draw(float (*rgb)[3], float f, double t, float sun) const {
    float day, glow; outside(sun, day, glow);
    for (int i = 0; i < PIXELS; i++) {
      int x = i % N, y = i / N;
      float low = clamp01(y / 12.0f), *p = rgb[i];
      float c[3] = {0.004f + 0.05f * day * (1 - day * 0.4f) + 0.75f * glow * low * low, 0.008f + 0.20f * day + 0.20f * glow * low * low, 0.035f + 0.42f * day + 0.05f * glow};
      if (day < 0.3f && y < 8 && grain(x + 40, y) > 0.93f) { float v = (1 - day * 3) * (0.16f + 0.1f * sinf((float)fmod(t * (1 + grain(y, x)), 2 * M_PI))); c[0] += v; c[1] += v; c[2] += v * 1.2f; }  // stars
      static const uint8_t FAR[N] = {9, 9, 7, 7, 7, 4, 4, 10, 10, 6, 6, 6, 9, 9, 3, 3};  // a second row of buildings, hazy with distance
      if (y >= FAR[x]) { c[0] = 0.010f + 0.05f * day + 0.10f * glow; c[1] = 0.016f + 0.10f * day + 0.03f * glow; c[2] = 0.05f + 0.18f * day; }
      for (int n = 0; n < NEARBY; n++) {
        const Block& b = blocks()[n];
        if (x < b.x || x >= b.x + b.wide || y < b.top) continue;
        c[0] = 0.003f + 0.045f * day; c[1] = 0.003f + 0.05f * day; c[2] = 0.006f + 0.07f * day;
      }
      if (lit[y][x] > 0.01f) {
        float kind = grain(x * 3, y * 7 + 5), v = lit[y][x] * (0.75f + 0.25f * grain(y, x * 5));
        if (kind > 0.88f) { v *= 0.45f + 0.3f * grain((int)fmod(t * 7, 5000), x); c[0] += 0.12f * v; c[1] += 0.4f * v; c[2] += 1.0f * v; }  // someone is watching TV
        else if (kind > 0.72f) { c[0] += 0.65f * v; c[1] += 0.72f * v; c[2] += 0.7f * v; }
        else { c[0] += v; c[1] += (0.36f + 0.16f * kind) * v; c[2] += 0.06f * v; }
      }
      if (y == 2 && x == 6) { float v = fmod(t, 2.4) < 1.2 ? 0.7f : 0.05f; c[0] += v; c[1] += 0.02f * v; }  // a tower light
      if (y >= TRACK) {  // the bridge, then the street
        c[0] = c[1] = 0.012f + 0.05f * day; c[2] = 0.018f + 0.05f * day;
        if (y == TRACK) {
          float along = trainAt - x;  // 0 at the front of the train
          if (along > 0 && along < 22) { bool gap = fmodf(along, 5.5f) < 0.9f; if (!gap) { c[0] = 0.95f; c[1] = 0.62f; c[2] = 0.24f; } }
          else if (along <= 0 && along > -4) { float v = 0.35f * (1 + along / 4); c[0] += v; c[1] += v; c[2] += v * 0.8f; }  // its headlight
        }
      }
      for (int k = 0; k < 3; k++) p[k] += f * c[k];
    }
    for (int n = 0; n < 5; n++) {  // cars, white coming and red going
      bool going = n % 2; float speed = 2.2f + 1.3f * grain(n, 3), x = (float)fmod(t * speed + n * 9.3, 30) - 6;
      if (going) x = N - x;
      Ants::speck(rgb, x, going ? 15 : 14.6f, 1, going ? 0.02f : 0.85f, going ? 0.01f : 0.6f, f * (going ? 0.5f : 0.42f));
    }
  }
};

// Scuffle: a blue orb and an orange one that can't leave each other alone. Orange starts most of it. Blue hits harder.
struct Scuffle {
  enum Mood { DRIFT, CIRCLE, SNEAK, POUNCE, CHASE, BACK_OFF, CLASH, SULK, CUDDLE };
  struct Orb { float x, y, vx, vy, wobble, dim, tx, ty; } orb[2];  // 0 is blue, 1 is orange
  struct Bit { float x, y, vx, vy, life; int from; } bits[12];
  Mood mood = DRIFT;
  bool ready = false;
  int who = 1;             // the one doing something: sneaking, pouncing, chasing or sulking
  float left = 0, spin = 0, turn = 1, flash = 0, flashX = 0, flashY = 0;
  int hits[2] = {0, 0}, rounds = 0;
  uint32_t dice = 4242;
  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }

  void start() {
    for (int n = 0; n < 2; n++) { orb[n] = {}; orb[n].x = n ? 12 : 3; orb[n].y = n ? 5 : 10; orb[n].tx = orb[n].x; orb[n].ty = orb[n].y; }
    for (auto& b : bits) b.life = 0;
    flash = 0; ready = true; go(DRIFT, 3);
  }
  void go(Mood m, float seconds) { mood = m; left = seconds; turn = roll() < 0.5f ? -1 : 1; }
  void pull(Orb& o, float x, float y, float strength, float top, float dt) {  // steer toward a spot, up to a top speed
    float dx = x - o.x, dy = y - o.y, d = hypotf(dx, dy) + 0.01f, want = fminf(top, d * 3);
    float k = 1 - expf(-dt * strength);
    o.vx += (dx / d * want - o.vx) * k; o.vy += (dy / d * want - o.vy) * k;
  }
  void hit(int by, float power) {  // one sends the other flying
    Orb &a = orb[by], &b = orb[1 - by];
    float dx = b.x - a.x, dy = b.y - a.y, d = hypotf(dx, dy) + 0.01f; dx /= d; dy /= d;
    power *= by == 0 ? 1.35f : 1;
    b.vx = dx * power; b.vy = dy * power; a.vx = -dx * power * 0.35f; a.vy = -dy * power * 0.35f;
    b.wobble = 1; a.wobble = fmaxf(a.wobble, 0.5f);
    spark((a.x + b.x) / 2, (a.y + b.y) / 2, power / 22, 5);
    hits[by]++;
  }
  void spark(float x, float y, float bright, int count) {
    flash = bright; flashX = x; flashY = y;
    for (auto& b : bits) if (b.life <= 0 && count-- > 0) { float a = roll() * 2 * (float)M_PI, v = 7 + 9 * roll(); b = {x, y, cosf(a) * v, sinf(a) * v, 1, count % 2}; }
  }
  void step(float dt) {
    if (!ready) start();
    if (dt <= 0) return;
    left -= dt;
    Orb &a = orb[who], &b = orb[1 - who];
    float dx = b.x - a.x, dy = b.y - a.y, d = hypotf(dx, dy) + 0.01f, mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2;
    bool touching = d < 3.5f;
    switch (mood) {
      case DRIFT:  // wandering, never too far apart
        for (int n = 0; n < 2; n++) {
          Orb& o = orb[n]; const Orb& p = orb[1 - n];
          if (hypotf(o.tx - o.x, o.ty - o.y) < 1.2f || roll() < dt * 0.3f) { o.tx = 2.5f + 10 * roll(); o.ty = 2.5f + 10 * roll(); }
          float px = o.x - p.x, py = o.y - p.y, near = hypotf(px, py) + 0.01f, away = near < 5 ? (5 - near) * 0.8f : 0;
          pull(o, o.tx + px / near * away, o.ty + py / near * away, 1.6f, n ? 3.4f : 2.5f, dt);
        }
        if (left <= 0) {
          rounds++;
          float r = roll();
          if (r < 0.3f) go(CIRCLE, 2 + 1.5f * roll());
          else if (r < 0.75f) { who = roll() < 0.7f; go(SNEAK, 1.6f + roll()); }
          else if (r < 0.88f) go(BACK_OFF, 0.9f);
          else go(CUDDLE, 3 + 2 * roll());
        }
        break;
      case CIRCLE: {  // sizing each other up
        spin += dt * turn * 2.6f;
        float r = 3.6f + 0.5f * sinf(left * 3), cx = 7.5f + (mx - 7.5f) * 0.6f, cy = 7.5f + (my - 7.5f) * 0.6f;
        float now = atan2f(orb[0].y - my, orb[0].x - mx) + turn * 0.7f;
        for (int n = 0; n < 2; n++) pull(orb[n], cx + cosf(now + n * (float)M_PI) * r, cy + sinf(now + n * (float)M_PI) * r, 7, 9, dt);
        if (left <= 0) { if (roll() < 0.55f) go(BACK_OFF, 0.7f); else { who = roll() < 0.7f; go(POUNCE, 1.2f); } }
        break;
      }
      case SNEAK:  // creeping up in little starts, while the other one looks elsewhere
        pull(a, b.x - dx / d * 4.6f, b.y - dy / d * 4.6f, 5, fmodf(left, 0.7f) < 0.35f ? 4.2f : 0.3f, dt);
        pull(b, b.tx, b.ty, 1.5f, 1.3f, dt);
        if (left <= 0) go(POUNCE, 1.3f);
        break;
      case POUNCE:
        pull(a, b.x + b.vx * 0.08f, b.y + b.vy * 0.08f, 9, who ? 21 : 17, dt);
        if (touching) {
          hit(who, 22);
          float r = roll();
          if (r < 0.62f) { who = 1 - who; go(CHASE, 2.4f + 2 * roll()); }        // now it wants revenge
          else if (r < 0.85f) { who = 1 - who; go(SULK, 2.6f); }
          else go(BACK_OFF, 0.9f);
        } else if (left <= 0) go(DRIFT, 2);  // missed
        break;
      case CHASE: {  // the one in front swerves away from the walls
        float away = fmaxf(0, 6 - d), side = turn * (0.9f + 0.5f * sinf(left * 5));
        float ex = dx / d - dy / d * side * 0.7f + (7.5f - b.x) * 0.16f, ey = dy / d + dx / d * side * 0.7f + (7.5f - b.y) * 0.16f, e = hypotf(ex, ey) + 0.01f;
        pull(b, b.x + ex / e * 5, b.y + ey / e * 5, 7, (1 - who ? 12.5f : 10.5f) * (0.6f + 0.08f * away), dt);
        if (left < 2.1f || b.wobble < 0.3f) pull(a, b.x, b.y, 5, who ? 12.5f : 11, dt);
        if (touching && a.wobble < 0.35f) { hit(who, 19); if (roll() < 0.4f) { who = 1 - who; left = fmaxf(left, 1.6f); } else go(roll() < 0.4f ? SULK : DRIFT, 2.6f), who = mood == SULK ? 1 - who : who; }
        else if (left <= 0) go(roll() < 0.5f ? BACK_OFF : DRIFT, roll() < 0.5f ? 0.9f : 2);
        break;
      }
      case BACK_OFF:  // winding up, trembling
        for (int n = 0; n < 2; n++) {
          Orb& o = orb[n]; float s = n == who ? -1 : 1, cx = 7.5f + s * dx / d * 6, cy = 7.5f + s * dy / d * 6;
          pull(o, cx, cy, 8, 11, dt);
          if (left < 0.4f) { o.x += (roll() - 0.5f) * 0.35f; o.y += (roll() - 0.5f) * 0.35f; }
        }
        if (left <= 0) go(CLASH, 1.2f);
        break;
      case CLASH:
        pull(a, b.x, b.y, 10, 24, dt); pull(b, a.x, a.y, 10, 24, dt);
        if (touching) {
          for (int n = 0; n < 2; n++) { float s = n == who ? -1 : 1, p = n ? 23 : 16; orb[n].vx = s * dx / d * p; orb[n].vy = s * dy / d * p; orb[n].wobble = 1; }  // orange flies farther
          spark(mx, my, 1.5f, 10);
          hits[0]++; hits[1]++;
          who = roll() < 0.7f;
          float r = roll();
          if (r < 0.3f) go(CLASH, 1.5f), left = 1.5f, mood = BACK_OFF; else if (r < 0.6f) go(CHASE, 3); else if (r < 0.8f) go(SULK, 2.6f); else go(CUDDLE, 3.5f);
        } else if (left <= 0) go(DRIFT, 2);
        break;
      case SULK:  // who sits by the wall, and the other one comes to check
        if (left < 2) pull(a, a.x < 7.5f ? 1.9f : 13.1f, a.y, 2.5f, 1.6f, dt);
        a.dim += (1 - a.dim) * clamp01(dt * 4);
        if (left < 1.5f) pull(b, a.x - (a.x < 7.5f ? -4 : 4), a.y + sinf(left * 9) * 0.8f, 3, 4.5f, dt); else pull(b, b.x, b.y, 3, 1, dt);
        if (left <= 0) go(roll() < 0.7f ? CUDDLE : DRIFT, 3);
        break;
      case CUDDLE: {  // friends again, for now
        float now = atan2f(orb[0].y - my, orb[0].x - mx) + turn * 0.45f, r = 1.55f + 0.25f * sinf(left * 2.5f), cx = mx + (7.5f - mx) * 0.3f, cy = my + (7.5f - my) * 0.3f;
        for (int n = 0; n < 2; n++) pull(orb[n], cx + cosf(now + n * (float)M_PI) * r, cy + sinf(now + n * (float)M_PI) * r, 4, 3.5f, dt);
        if (left <= 0) { who = roll() < 0.75f; if (roll() < 0.6f) { hit(who, 15); go(CHASE, 2.5f); who = 1 - who; } else go(DRIFT, 3); }  // and somebody ruins it
        break;
      }
    }
    for (auto& o : orb) {
      o.x += o.vx * dt; o.y += o.vy * dt;
      for (int k = 0; k < 2; k++) {  // bounce off the edges
        float &p = k ? o.y : o.x, &v = k ? o.vy : o.vx;
        if (p < 1.5f) { p = 1.5f; if (v < -8) o.wobble = 1; v = fabsf(v) * 0.55f; }
        if (p > 13.5f) { p = 13.5f; if (v > 8) o.wobble = 1; v = -fabsf(v) * 0.55f; }
      }
      o.wobble *= expf(-dt * 2.6f);
      if (mood != SULK) o.dim *= expf(-dt * 3);
    }
    flash *= expf(-dt * 9);
    for (auto& b : bits) if (b.life > 0) { b.x += b.vx * dt; b.y += b.vy * dt; b.vx *= expf(-dt * 3); b.vy *= expf(-dt * 3); b.life -= dt * 2.2f; }
  }
  void draw(float (*rgb)[3], float f, double t) const {
    static const float CORE[2][3] = {{0.0f, 0.36f, 1.0f}, {1.0f, 0.25f, 0.004f}};
    for (int n = 0; n < 2; n++) {
      const Orb& o = orb[n];
      float speed = hypotf(o.vx, o.vy), ux = speed > 0.1f ? o.vx / speed : 1, uy = speed > 0.1f ? o.vy / speed : 0;
      float shake = o.wobble * 0.38f * sinf((float)fmod(t * 26, 2 * M_PI)), reach = 1 + fminf(0.5f, speed * 0.028f) + shake;  // stretched when fast, jelly when hit
      float size = 1.62f * (1 - 0.25f * o.dim) * (1 + 0.05f * sinf((float)fmod(t * 2.3 + n * 2, 2 * M_PI))), bright = 1 - 0.68f * o.dim;
      for (int i = 0; i < PIXELS; i++) {
        float dx = i % N - o.x, dy = i / N - o.y, along = (dx * ux + dy * uy) / (size * reach), across = (dx * -uy + dy * ux) * reach / size, q = along * along + across * across;
        if (q > 14) continue;
        float body = clamp01(1.45f - q * 0.62f), halo = 0.13f * expf(-q * 0.33f), hot = 0.30f * expf(-q * 2.4f);
        for (int k = 0; k < 3; k++) rgb[i][k] += f * bright * (CORE[n][k] * (body + halo) + hot);
      }
    }
    if (flash > 0.02f) for (int i = 0; i < PIXELS; i++) { float q = powf(i % N - flashX, 2) + powf(i / N - flashY, 2), v = f * flash * expf(-q / (3 + 9 * (1.5f - fminf(1.5f, flash)))); for (int k = 0; k < 3; k++) rgb[i][k] += v * (k == 2 ? 0.9f : k ? 0.9f : 1); }
    for (auto& b : bits) if (b.life > 0) { const float* c = CORE[b.from]; Ants::speck(rgb, b.x, b.y, 0.4f + c[0], 0.4f + c[1], 0.4f + c[2], f * 0.7f * b.life); }
  }
};
