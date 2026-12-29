// Orbarium: one to three orbs that live on the panel. Nothing here is a fixed show. Each orb has needs that rise and
// fall (energy, boredom, company), a character that weighs them, and feelings about the others that build up over time.
// Whatever it wants most at the moment is what it does. People see plain shapes as alive when they move with a goal,
// change speed and direction by themselves and react to each other (Heider and Simmel, 1944), so that's what they do.
#pragma once

// What someone can choose. It's saved as it is, so only add to the end.
struct TankSetup {
  struct One { uint8_t rgb[3], size, bold, lively, social; } one[3] = {  // colors are what the LEDs get, the rest is 0 to 100
    {{0, 140, 255}, 55, 75, 70, 55}, {{255, 60, 0}, 40, 30, 45, 85}, {{110, 0, 255}, 75, 50, 25, 30}};
  uint8_t count = 3, pace = 50, tail = 1;  // tail: 0 none, 1 short, 2 long
  int8_t bond[3] = {15, 5, 5};             // how they feel about each other, -100 to 100: first and second, first and third, second and third
  // Since 0.51. All single bytes, so a save from before is the first 27 of them and the rest keeps these values.
  static constexpr int LETTERS = 49;
  char name[3][LETTERS] = {};              // empty means it goes by its color
  uint8_t born[3][4] = {};                 // when, in seconds since 1970. 0 means it's all grown up
  uint8_t used[3] = {};                    // how used to the ball it is, 0 to 100
  uint8_t haunt[3][9] = {}, hours[3][4] = {};  // where and when good things happened to it, 0 to 100
  uint8_t toy = 0;                         // 1 with a ball in the tank
  uint32_t bornAt(int n) const { uint32_t v = 0; for (int k = 0; k < 4; k++) v = v << 8 | born[n][k]; return v; }
  void setBorn(int n, uint32_t v) { for (int k = 0; k < 4; k++) born[n][k] = v >> (24 - 8 * k); }
  bool fine() const {
    if (toy > 1) return false;
    for (int n = 0; n < 3; n++) {
      if (name[n][LETTERS - 1] || used[n] > 100) return false;
      for (int v : haunt[n]) if (v > 100) return false;
      for (int v : hours[n]) if (v > 100) return false;
    }
    if (count < 1 || count > 3 || pace > 100 || tail > 2) return false;
    for (auto& o : one) if (o.size > 100 || o.bold > 100 || o.lively > 100 || o.social > 100 || o.rgb[0] + o.rgb[1] + o.rgb[2] < 20) return false;
    for (int b : bond) if (b < -100 || b > 100) return false;
    return true;
  }
};

struct Tank {
  // The page has words for these, in this order
  enum Act { IDLE, WANDER, PATROL, ZOOM, SPIN, HELLO, VISIT, GREET, FOLLOW, TAG, RUN, DANCE, SPACE, NAP, SNACK, WATCH, STARTLED, PLAY, CURIOUS, ACTS };
  enum Feeling { CALM, HAPPY, GRUMPY, EXCITED };
  static constexpr uint32_t OLD = 1, WEEK = 7 * 86400;  // OLD marks one that was born before the time was known
  static constexpr int TRAIL = 14, CRUMBS = 5;
  static constexpr float TRAIL_STEP = 0.07f;
  struct Orb {
    float x, y, vx, vy, tx, ty;      // where it is, how it moves, and where it wants to be
    float eyeX, eyeY;                // where its attention is: the bright spot inside leans that way
    float spark, bored, lonely;      // its needs, 0 to 1. spark is how much energy it has left
    float left, wind, age, glance;   // seconds: until it stops this, before it sets off, since it began, until it looks elsewhere
    float wobble, dim, near, full, spin, breath, shy;
    float joy, thrill, fromX, fromY;  // -1 grumpy to 1 happy, 0 to 1 excited, and where the last scare came from
    int act, with, last;
    float stale[ACTS];               // what it did lately, so it wants something else
    float trail[TRAIL][2];
  } orb[3];
  struct Crumb { float x, y, age; bool there; } crumb[CRUMBS] = {};
  struct Bit { float x, y, vx, vy, life; } bits[10] = {};
  struct Ball { float x, y, vx, vy, roll; int by; float since; } ball = {};
  TankSetup set;
  float used[3] = {}, haunt[3][9] = {}, hours[3][4] = {}, grow[3] = {1, 1, 1};
  uint32_t now = 0;  // seconds since 1970, 0 before that's known
  float hour = -1;
  float bond[3] = {0.15f, 0.05f, 0.05f};
  bool ready = false, night = false;
  float trailAge = 0;
  uint32_t dice = 977;
  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }

  static int pair(int a, int b) { return a + b - 1; }
  float bold(int n) const { return set.one[n].bold / 100.0f; }
  float lively(int n) const { return set.one[n].lively / 100.0f; }
  float social(int n) const { return set.one[n].social / 100.0f; }
  float size(int n) const { return (0.9f + 0.85f * set.one[n].size / 100.0f) * (0.5f + 0.5f * grow[n]); }
  float pace() const { return (0.5f + 1.0f * set.pace / 100.0f) * (night ? 0.55f : 1); }
  float apart(int a, int b) const { return hypotf(orb[a].x - orb[b].x, orb[a].y - orb[b].y); }
  float room(int a, int b) const { return (size(a) + size(b)) * 1.12f; }  // how close is touching
  void like(int a, int b, float more) { float& v = bond[pair(a, b)]; v = fmaxf(-1, fminf(1, v + more * (more > 0 ? 1 - fmaxf(0, v) * 0.8f : 1 + fminf(0, v) * 0.8f))); }
  // How well two characters go together. Their feelings drift toward this, and what happens between them pushes that around.
  float match(int a, int b) const { return 0.75f * (1 - fabsf(lively(a) - lively(b)) * 1.3f) + 0.55f * (social(a) + social(b)) - 0.75f; }
  static int placeOf(float x, float y) { int a = (int)(x / 5.01f), b = (int)(y / 5.01f); return (b < 0 ? 0 : b > 2 ? 2 : b) * 3 + (a < 0 ? 0 : a > 2 ? 2 : a); }
  static int partOf(float h) { return h < 5 || h >= 21 ? 3 : h < 12 ? 0 : h < 17 ? 1 : 2; }  // morning, afternoon, evening, night
  // Favorites come from what happens to it. A good moment counts for the place and the time of day it happened in.
  void good(int n, float much) {
    auto count = [](float* v, int size, int at, float much) { v[at] += much; if (v[at] > 100) for (int k = 0; k < size; k++) v[k] *= 0.8f; };
    count(haunt[n], 9, placeOf(orb[n].x, orb[n].y), much);
    if (hour >= 0) count(hours[n], 4, partOf(hour), much * 0.5f);
    orb[n].joy = fminf(1, orb[n].joy + (much > 5 ? 0.5f : much * 0.08f));
  }
  static int favorite(const float* v, int size, float least) {  // -1 until one clearly stands out
    int best = 0;
    for (int k = 1; k < size; k++) if (v[k] > v[best]) best = k;
    for (int k = 0; k < size; k++) if (k != best && v[k] * 1.15f > v[best]) return -1;
    return v[best] >= least ? best : -1;
  }
  int lovesPlace(int n) const { return favorite(haunt[n], 9, 12); }
  int lovesTime(int n) const { return favorite(hours[n], 4, 14); }
  int lovesFriend(int n) const {
    int best = -1;
    for (int m = 0; m < set.count; m++) if (m != n && bond[pair(n, m)] > 0.4f && (best < 0 || bond[pair(n, m)] > bond[pair(n, best)])) best = m;
    return best;
  }
  bool itsTime(int n) const { return hour >= 0 && lovesTime(n) == partOf(hour); }
  Feeling feeling(int n) const { const Orb& o = orb[n]; return o.act == NAP ? CALM : o.joy < -0.3f ? GRUMPY : o.thrill > 0.68f ? EXCITED : o.joy > 0.42f ? HAPPY : CALM; }
  void upset(int n, float much) { orb[n].joy = fmaxf(-1, orb[n].joy - much * 1.6f); }
  float baby(int n) const { return 1 - grow[n]; }
  void ages() {  // it takes a week to grow up
    for (int n = 0; n < 3; n++) {
      uint32_t from = set.bornAt(n);
      if (from == OLD && now) set.setBorn(n, from = now);
      grow[n] = !from ? 1 : from == OLD || !now || now < from ? 0 : fminf(1, (float)(now - from) / (float)WEEK);
    }
  }
  bool easy(int n) const { int a = orb[n].act; return a <= PATROL || a == VISIT || a == FOLLOW || a == WATCH || a == CURIOUS; }  // doesn't mind being interrupted

  void birth(int n) {
    Orb& o = orb[n]; o = {};
    o.x = o.tx = 3 + 9 * roll(); o.y = o.ty = 3 + 9 * roll(); o.eyeX = 7.5f; o.eyeY = 7.5f;
    o.spark = 0.55f + 0.4f * roll(); o.bored = 0.3f + 0.4f * roll(); o.lonely = 0.3f * roll(); o.with = -1; o.last = IDLE; o.breath = 6 * roll();
    for (auto& p : o.trail) { p[0] = o.x; p[1] = o.y; }
    begin(n, IDLE, 0.4f + roll());
  }
  void start() {
    ages();
    for (int n = 0; n < 3; n++) {
      birth(n); bond[n] = set.bond[n] / 100.0f; used[n] = set.used[n] / 100.0f;
      for (int k = 0; k < 9; k++) haunt[n][k] = set.haunt[n][k];
      for (int k = 0; k < 4; k++) hours[n][k] = set.hours[n][k];
    }
    if (set.toy) toss();
    for (auto& c : crumb) c.there = false;
    for (auto& b : bits) b.life = 0;
    ready = true;
  }
  // One of the page's sliders: 0 how many, 1 pace, 2 tails, and for each orb 10, 20 or 30 plus size, bold, lively, social
  void change(int slot, int v) {
    if (v < 0) return;
    if (slot == 0) {
      int was = set.count; set.count = v < 1 ? 1 : v > 3 ? 3 : v;
      for (int n = was; n < set.count; n++) if (ready) birth(n);
    }
    if (v > 100) v = 100;
    if (slot == 1) set.pace = v;
    if (slot == 2) set.tail = v > 2 ? 2 : v;
    if (slot == 3 && set.toy != (v > 0)) { set.toy = v > 0; if (set.toy) toss(); }
    if (slot == 4 && v < 3) restart(v);
    int n = slot / 10 - 1, k = slot % 10;
    if (n < 0 || n > 2 || k > 3) return;
    auto& o = set.one[n];
    (k == 0 ? o.size : k == 1 ? o.bold : k == 2 ? o.lively : o.social) = v;
  }
  void paint(int n, int rgb) {
    if (n < 0 || n > 2) return;
    for (int k = 0; k < 3; k++) set.one[n].rgb[k] = rgb >> (16 - 8 * k);
    if (!set.fine()) set.one[n].rgb[0] = 255;  // too dark to see
  }
  void toss() { bool left = roll() < 0.5f; ball = {left ? 1.5f : 13.5f, 2 + 5 * roll(), (left ? 1 : -1) * (7 + 4 * roll()), 3 + 3 * roll(), 0, -1, 9}; }
  void fresh(int n) {  // a baby that knows nothing yet
    set.setBorn(n, now ? now : OLD); set.used[n] = 0;
    memset(set.haunt[n], 0, sizeof set.haunt[n]); memset(set.hours[n], 0, sizeof set.hours[n]);
  }
  void restart(int n) {  // the same color, name and character, but from the beginning
    remember(); fresh(n);
    for (int m = 0; m < 3; m++) if (m != n) set.bond[pair(n, m)] = 5;
    float was[3][2]; for (int m = 0; m < 3; m++) { was[m][0] = orb[m].x; was[m][1] = orb[m].y; }
    bool there = ready; start();
    if (there) for (int m = 0; m < 3; m++) { Orb& o = orb[m]; o.x = o.tx = was[m][0]; o.y = o.ty = was[m][1]; for (auto& p : o.trail) { p[0] = o.x; p[1] = o.y; } }
  }
  void rename(int n, const char* text) { if (n >= 0 && n < 3) { memset(set.name[n], 0, sizeof set.name[n]); strncpy(set.name[n], text, sizeof set.name[n] - 1); } }
  void begin(int n, Act act, float seconds, int with = -1) {
    Orb& o = orb[n];
    o.last = o.act; o.stale[act] = 1; o.act = act; o.left = seconds; o.with = with; o.age = 0; o.spin = roll() < 0.5f ? -1 : 1;
    // It looks where it's going before it goes. Lazy and shy ones take their time.
    bool rush = act == RUN || act == STARTLED || act == GREET || act == DANCE;
    o.wind = rush ? 0 : (0.15f + 0.45f * roll() * (1.3f - lively(n))) / fminf(1, pace());
  }
  void done(int n) {  // what it was doing with another ends for both
    int m = orb[n].with, act = orb[n].act;
    begin(n, IDLE, 0.3f + (1.4f - lively(n)) * roll() * 1.2f);
    if (m >= 0 && orb[m].with == n && (act == GREET || act == TAG || act == RUN || act == DANCE)) begin(m, IDLE, 0.4f + (1.4f - lively(m)) * roll() * 1.2f);
  }
  void spot(int n) {  // somewhere new. Shy ones keep to the walls, bold ones cross the middle
    Orb& o = orb[n];
    float best = -99, bx = 7.5f, by = 7.5f;
    for (int tries = 0; tries < 5; tries++) {
      float x = 1.8f + 11.4f * roll(), y = 1.8f + 11.4f * roll();
      if (roll() > bold(n) + 0.15f) (roll() < 0.5f ? x : y) = roll() < 0.5f ? 1.9f : 13.1f;
      float good = fminf(6, hypotf(x - o.x, y - o.y));
      for (int m = 0; m < set.count; m++) if (m != n) good += fminf(6, hypotf(x - orb[m].x, y - orb[m].y)) * (0.9f - 1.5f * social(n));
      if (good > best) { best = good; bx = x; by = y; }
    }
    o.tx = bx; o.ty = by;
    int love = lovesPlace(n);
    if (love >= 0 && roll() < 0.35f) { o.tx = 2.2f + 5.1f * (love % 3) + roll() - 0.5f; o.ty = 2.2f + 5.1f * (love / 3) + roll() - 0.5f; }  // its favorite spot
  }

  // ---- wanting ----
  void think(int n) {
    Orb& o = orb[n];
    float want[ACTS] = {}, b = bold(n), e = lively(n), s = social(n);
    int with[ACTS]; for (int& w : with) w = -1;
    float awake = clamp01((o.spark - 0.15f) / 0.35f);
    want[IDLE] = 0.22f + 0.25f * (1 - e);
    want[WANDER] = 0.3f + 0.7f * o.bored;
    want[PATROL] = 0.25f + 0.4f * o.bored * (1.3f - b);
    want[ZOOM] = 0.35f * e * e * awake + 1.1f * e * awake * o.bored;
    want[SPIN] = (0.3f + 0.4f * o.bored) * e * awake + (set.count == 1 ? 0.12f : 0);
    want[HELLO] = b * awake * (0.4f + 0.25f * o.bored + (set.count == 1 ? 0.25f * o.lonely : 0));
    want[NAP] = 1.6f * (1 - o.spark) * (1 - o.spark) + (o.spark < 0.18f ? 0.8f : 0) + (night ? 1.6f : 0);
    for (int m = 0; m < set.count; m++) if (m != n) {
      const Orb& p = orb[m];
      float like = bond[pair(n, m)], d = apart(n, m);
      bool asleep = p.act == NAP, busy = !easy(m);
      auto maybe = [&](Act a, float v) { v += 0.08f * roll(); if (v > want[a]) { want[a] = v; with[a] = m; } };
      if (!asleep && !busy) {
        maybe(VISIT, (0.4f * s + o.lonely * (0.2f + 1.1f * s) + 0.25f * like) * (0.55f + 0.45f * b));
        maybe(FOLLOW, 0.55f * s * (1 - 0.6f * b) * (0.5f + like));
        maybe(TAG, e * awake * (0.35f + 1.2f * o.bored) * (0.65f + 0.35f * like) * (0.5f + 0.5f * b));
        if (like > 0.15f) maybe(DANCE, 0.6f * like * (0.35f + 0.65f * s) * awake);
      }
      if (d < 5) maybe(SPACE, (1 - s) * 0.65f - 0.4f * like + (like < -0.3f ? 0.3f : 0));
    }
    if (set.toy) {
      if (used[n] < 0.5f - 0.35f * b) want[CURIOUS] = 0.45f + 0.35f * o.bored;       // what is that thing?
      else want[PLAY] = e < 0.22f ? 0.1f : awake * (0.1f + 0.5f * e + 0.6f * o.bored);
    }
    if (o.joy < -0.3f) { want[SPACE] *= 1.5f; want[NAP] *= 1.5f; want[TAG] *= 0.4f; want[DANCE] *= 0.3f; want[HELLO] *= 0.3f; }
    if (baby(n) > 0.4f) { want[FOLLOW] *= 1.6f; want[NAP] *= 1.25f; }
    int best = IDLE;
    for (int a = 0; a < ACTS; a++) {
      if (want[a] <= 0) continue;
      want[a] += 0.35f * roll() - (a == NAP ? 0 : a == IDLE ? 0.2f : a == WANDER ? 0.3f : 0.7f) * o.stale[a];
      if (want[a] > want[best]) best = a;
    }
    int m = with[best];
    switch (best) {
      case IDLE: begin(n, IDLE, 0.7f + 2.2f * roll() * (1.3f - e)); break;
      case WANDER: spot(n); begin(n, WANDER, 3 + 4 * roll()); break;
      case PATROL: begin(n, PATROL, 5 + 4 * roll()); corner(n); break;
      case ZOOM: spot(n); begin(n, ZOOM, 1.8f + 2.2f * roll()); break;
      case SPIN: begin(n, SPIN, 1.6f + 1.4f * roll()); o.tx = fmaxf(4.5f, fminf(10.5f, o.x)); o.ty = fmaxf(4.5f, fminf(10.5f, o.y)); break;
      case HELLO: begin(n, HELLO, 3.6f); break;
      case VISIT: begin(n, VISIT, 6, m); break;
      case FOLLOW: begin(n, FOLLOW, 4 + 4 * roll(), m); break;
      case TAG: invite(n, m, TAG, RUN, 4 + 4 * roll()); break;
      case DANCE: invite(n, m, DANCE, DANCE, 3.5f + 3 * roll()); break;
      case SPACE: begin(n, SPACE, 2 + 2 * roll(), m); break;
      case PLAY: begin(n, PLAY, 6 + 6 * roll()); break;
      case CURIOUS: begin(n, CURIOUS, 4 + 3 * roll()); break;
      case NAP: bed(n); begin(n, NAP, night ? 40 + 50 * roll() : 12 + 12 * roll()); break;
    }
  }
  // Asking another to play. It may not feel like it.
  void invite(int n, int m, Act mine, Act theirs, float seconds) {
    float like = bond[pair(n, m)], mood = 0.35f + 0.6f * like + 0.35f * (social(m) - 0.5f) + 0.5f * (orb[m].spark - 0.45f) + 0.3f * (orb[m].bored - 0.3f) + 0.3f * (roll() - 0.5f);
    if (mood > 0.25f) { begin(n, mine, seconds, m); begin(m, theirs, seconds, n); return; }
    begin(m, SPACE, 1.6f + roll(), n); like_not(n, m, 0.03f); upset(n, 0.3f);
    begin(n, WATCH, 1.2f, m);  // left standing there
  }
  void like_not(int a, int b, float less) { like(a, b, -less); upset(a, 0.12f); upset(b, 0.12f); }
  void corner(int n) {  // the next corner along the walls
    Orb& o = orb[n];
    bool left = o.x < 7.5f, top = o.y < 7.5f, flat = (left == top) == (o.spin > 0);  // which wall to follow from here
    o.tx = (flat ? !left : left) ? 1.9f : 13.1f; o.ty = (flat ? top : !top) ? 1.9f : 13.1f;
  }
  void bed(int n) {  // next to a friend, or away from everyone in a corner
    Orb& o = orb[n];
    int friendly = -1;
    for (int m = 0; m < set.count; m++) if (m != n && bond[pair(n, m)] > 0.2f && (orb[m].act == NAP || night) && (friendly < 0 || bond[pair(n, m)] > bond[pair(n, friendly)])) friendly = m;
    if (friendly >= 0 && orb[friendly].act == NAP) {
      const Orb& p = orb[friendly];
      float a = atan2f(o.y - p.ty, o.x - p.tx), r = room(n, friendly) * 0.92f;
      for (int k = 0; k < 12; k++) {  // a side with space for it
        o.tx = p.tx + cosf(a) * r; o.ty = p.ty + sinf(a) * r;
        bool ok = o.tx > 1.8f && o.tx < 13.2f && o.ty > 1.8f && o.ty < 13.2f;
        for (int m = 0; m < set.count; m++) if (m != n && m != friendly && hypotf(o.tx - orb[m].tx, o.ty - orb[m].ty) < room(n, m) * 0.85f) ok = false;
        if (ok) return;
        a += 0.55f;
      }
    }
    int love = lovesPlace(n);
    if (love >= 0 && roll() < 0.6f) {
      float x = 2.6f + 4.9f * (love % 3), y = 2.6f + 4.9f * (love / 3); bool taken = false;
      for (int m = 0; m < set.count; m++) if (m != n && hypotf(x - orb[m].x, y - orb[m].y) < room(n, m)) taken = true;
      if (!taken) { o.tx = x; o.ty = y; return; }
    }
    float far = -1;
    for (int k = 0; k < 6; k++) {
      float x = roll() < 0.5f ? 2.6f + 2 * roll() : 10.4f + 2 * roll(), y = 8.5f + 4 * roll() - (k > 3 ? 5 : 0), d = 20;
      for (int m = 0; m < set.count; m++) if (m != n) d = fminf(d, hypotf(x - orb[m].x, y - orb[m].y));
      d -= 0.3f * hypotf(x - o.x, y - o.y);
      if (d > far) { far = d; o.tx = x; o.ty = y; }
    }
  }

  // ---- moving ----
  void steer(int n, float x, float y, float top, float grip, float dt) {
    Orb& o = orb[n];
    float dx = x - o.x, dy = y - o.y, d = hypotf(dx, dy) + 0.01f, want = fminf(top * (o.joy < -0.3f && o.act != RUN ? 0.7f : 1), d * (2.8f + 2.2f * baby(n))), k = 1 - expf(-dt * grip * (1 - 0.55f * baby(n)));  // babies overshoot
    o.vx += (dx / d * want - o.vx) * k; o.vy += (dy / d * want - o.vy) * k;
  }
  void burst(float x, float y, int count) {
    for (auto& b : bits) if (b.life <= 0 && count-- > 0) { float a = roll() * 2 * (float)M_PI, v = 4 + 5 * roll(); b = {x, y, cosf(a) * v, sinf(a) * v, 1}; }
  }
  void feed(float x, float y) {
    if (set.toy && hypotf(ball.x - x, ball.y - y) < 1.9f) {  // that's a tap on the ball
      float a = hypotf(ball.x - x, ball.y - y) > 0.3f ? atan2f(ball.y - y, ball.x - x) : atan2f(7.5f - ball.y, 7.5f - ball.x) + roll() - 0.5f;
      ball.vx = cosf(a) * 13; ball.vy = sinf(a) * 13; return;
    }
    Crumb* c = &crumb[0];
    for (auto& k : crumb) { if (!k.there) { c = &k; break; } if (k.age > c->age) c = &k; }  // the oldest makes room
    *c = {fmaxf(1, fminf(14, x)), fmaxf(1, fminf(14, y)), 0, true};
  }
  int nearestCrumb(int n) const {
    int best = -1; float far = 99;
    for (int k = 0; k < CRUMBS; k++) if (crumb[k].there) { float d = hypotf(crumb[k].x - orb[n].x, crumb[k].y - orb[n].y); if (d < far) { far = d; best = k; } }
    return best;
  }
  void smell(int n, float dt) {  // a crumb of light: bold ones go right away, shy ones wait and watch first
    Orb& o = orb[n];
    int k = nearestCrumb(n);
    if (k < 0) { if (o.act == SNACK) done(n); o.shy = 0; return; }
    if (o.act == SNACK || o.act == STARTLED) return;
    if (o.act == NAP) { if (o.age < 2 || roll() > dt * 0.25f) return; }  // it takes a moment to wake up
    float crowd = 0;
    for (int m = 0; m < set.count; m++) if (m != n && hypotf(orb[m].x - crumb[k].x, orb[m].y - crumb[k].y) < 4) crowd = 1;
    float wait = (1 - bold(n)) * (4 + 2.5f * crowd) + 0.25f;
    o.shy += dt;
    int m = o.with, was = o.act;
    if (o.shy > wait) begin(n, SNACK, 20);
    else if (o.act != WATCH || o.with >= 0) begin(n, WATCH, wait + 1);
    if (o.act != was && m >= 0 && orb[m].with == n && (was == TAG || was == RUN || was == DANCE || was == GREET)) begin(m, IDLE, 0.3f);
  }

  void live(int n, float dt) {
    Orb& o = orb[n];
    float b = bold(n), e = lively(n), s = social(n), go = pace() * (1 - 0.2f * baby(n)), quick = (2.6f + 3.4f * e) * go, fast = (6.5f + 6 * e) * go, speed = hypotf(o.vx, o.vy);
    for (float& v : o.stale) v *= expf(-dt * go / 28);
    // Needs
    o.spark = clamp01(o.spark + dt * go * (o.act == NAP ? (o.dim > 0.5f ? 0.075f : 0) : o.act == IDLE || o.act == WATCH ? 0.012f : -0.002f - 0.0023f * speed * (1.35f - 0.7f * e)) * (1 + 0.6f * baby(n)) * (itsTime(n) ? 0.75f : 1));
    if (night) o.spark = fminf(o.spark, fmaxf(0.25f, o.spark - dt * 0.06f));
    o.bored = clamp01(o.bored + dt * (o.act == IDLE || o.act == NAP || o.act == FOLLOW ? 0.035f + 0.075f * e : o.act == WANDER || o.act == PATROL ? -0.05f : -0.14f) * (itsTime(n) ? 1.3f : 1));
    float close = 99;
    for (int m = 0; m < set.count; m++) if (m != n) close = fminf(close, apart(n, m));
    o.lonely = clamp01(o.lonely + dt * (close < 5 && set.count > 1 ? -0.09f : 0.02f + 0.06f * s));
    o.age += dt; o.breath += dt * (o.act == NAP ? 1.3f : 2.1f + 3.6f * (1 - o.spark) * clamp01(speed / 4 + 0.2f));
    smell(n, dt);
    o.joy *= expf(-dt / (o.act == NAP ? 8 : 30));  // sleeping on it helps
    if (close < 4.2f && s < 0.4f && o.act != NAP) o.joy = fmaxf(-1, o.joy - dt * 0.055f * (0.5f - s));  // crowded
    if (close > 5.5f && s < 0.4f && set.count > 1) o.joy = fminf(1, o.joy + dt * 0.07f * (0.5f - s) * 2);  // finally some peace
    if (o.spark < 0.4f && o.act != NAP) o.joy = fmaxf(-1, o.joy - dt * 0.03f);                          // overtired
    float buzz = o.act == SNACK || o.act == ZOOM ? 1 : o.act == TAG || o.act == RUN || o.act == PLAY ? 0.8f : o.act == WATCH && o.with < 0 ? 0.6f : 0;
    o.thrill += (buzz * (0.45f + 0.75f * e) - o.thrill) * (1 - expf(-dt * (buzz > 0 ? 1.2f : 0.7f)));
    if (o.act == NAP && o.dim > 0.5f) haunt[n][placeOf(o.x, o.y)] = fminf(100, haunt[n][placeOf(o.x, o.y)] + dt * 0.02f);
    if (baby(n) > 0.05f && speed > 2.5f && o.act != STARTLED && roll() < dt * 0.35f * baby(n)) {  // oops
      float s = roll() < 0.5f ? -1 : 1; o.wobble = 0.8f; o.vx += -o.vy * s * 0.9f; o.vy += o.vx * s * 0.5f; o.wind = 0.3f;
    }
    if (set.toy) {
      float bx = o.x - ball.x, by = o.y - ball.y, d = hypotf(bx, by) + 0.01f, coming = (ball.vx * bx + ball.vy * by) / d;
      if (d < 7) used[n] = fminf(1, used[n] + dt * (0.003f + 0.05f * b * b) * (o.act == CURIOUS ? 3 : 1));
      if (used[n] < 0.5f - 0.35f * b && d < 4 && coming > 3 && o.act != STARTLED && o.act != NAP && roll() < dt * 8) {
        if (o.with >= 0) done(n);
        begin(n, STARTLED, 1 + 1.2f * (1 - b)); o.fromX = ball.x; o.fromY = ball.y; o.vx = bx / d * 11; o.vy = by / d * 11; o.wobble = 0.8f; upset(n, 0.1f);
      }
    }
    // Something quick comes close: shy ones jump
    if (o.act != RUN && o.act != TAG && o.act != STARTLED && o.act != DANCE && o.act != GREET && o.act != NAP) for (int m = 0; m < set.count; m++) if (m != n) {
      const Orb& p = orb[m];
      float dx = o.x - p.x, dy = o.y - p.y, d = hypotf(dx, dy) + 0.01f, coming = (p.vx * dx + p.vy * dy) / d;
      if (d < 4.6f && coming > 6 && roll() < dt * 9 * (1.1f - b)) {
        begin(n, STARTLED, 0.9f + 1.2f * (1 - b), m); upset(n, 0.15f);
        o.vx = dx / d * 13; o.vy = dy / d * 13; o.wobble = 0.8f;
      }
    }
    float ex = 7.5f, ey = 7.5f;  // what it looks at
    bool looks = false;
    if ((o.left -= dt) <= 0 && o.act != GREET) { if (o.act == IDLE || o.act == NAP) { 
      bool woke = o.act == NAP;
      if (woke) { o.wobble = 0.45f; good(n, 2); }
      if (woke && night && roll() < 0.6f) { spot(n); begin(n, WANDER, 3); }  // up for a moment in the night
      else think(n);
    } else done(n); }  // it stretches as it wakes
    o.wind -= dt;
    bool off = o.wind <= 0;
    int m = o.with;
    const Orb* p = m >= 0 ? &orb[m] : nullptr;
    float dx = p ? p->x - o.x : 0, dy = p ? p->y - o.y : 0, d = hypotf(dx, dy) + 0.01f;
    if (!off) steer(n, o.x, o.y, 1, 4, dt);
    switch (o.act) {
      case IDLE:
        steer(n, o.x + 0.5f * sinf(o.breath * 0.4f + n), o.y + 0.5f * cosf(o.breath * 0.31f), 0.7f, 2.5f, dt);
        break;
      case WANDER: {
        ex = o.tx; ey = o.ty; looks = true;
        // Shy ones go in little starts, and stop to check
        float step = b < 0.45f ? (fmodf(o.age, 1.3f) < 0.55f + b ? 1.25f : 0.12f) : 1;
        if (off) steer(n, o.tx, o.ty, quick * step, 3.2f, dt);
        if (hypotf(o.tx - o.x, o.ty - o.y) < 1) { if (roll() < 0.35f) { spot(n); o.wind = 0.4f + 0.8f * roll(); } else done(n); }
        break;
      }
      case PATROL:
        ex = o.tx; ey = o.ty; looks = true;
        if (off) steer(n, o.tx, o.ty, quick * 1.1f, 4, dt);
        if (hypotf(o.tx - o.x, o.ty - o.y) < 1.2f) { corner(n); o.wind = 0.15f + 0.35f * roll(); }
        break;
      case ZOOM:
        ex = o.tx; ey = o.ty; looks = true;
        if (off) steer(n, o.tx, o.ty, fast * 1.35f, 6, dt);
        if (hypotf(o.tx - o.x, o.ty - o.y) < 2) spot(n);
        break;
      case SPIN: {  // after its own tail, faster and faster
        float a = atan2f(o.y - o.ty, o.x - o.tx) + o.spin * 0.9f, r = 2.3f;
        steer(n, o.tx + cosf(a) * r, o.ty + sinf(a) * r, fast * fminf(1.1f, 0.45f + o.age * 0.4f), 9, dt);
        ex = o.x + cosf(a + o.spin * 1.6f) * 5; ey = o.y + sinf(a + o.spin * 1.6f) * 5; looks = true;
        if (o.left < dt) o.wobble = 0.9f;  // dizzy
        break;
      }
      case HELLO:  // up to the glass, to look at whoever is there
        if (off) steer(n, 7.5f, 7.5f, quick * 1.2f, 3.5f, dt);
        ex = o.x + 1.2f * sinf(o.age * 2.2f); ey = o.y; looks = true;
        break;
      case VISIT:
        ex = p->x; ey = p->y; looks = true;
        if (p->act == NAP || p->act == ZOOM || p->act == SNACK) { done(n); break; }
        if (off) steer(n, p->x - dx / d * room(n, m) * 0.95f, p->y - dy / d * room(n, m) * 0.95f, quick * 1.25f, 3.5f, dt);
        if (d < room(n, m) * 1.25f) {
          bool glad = bond[pair(n, m)] + 0.8f * (social(m) - 0.35f) + 0.5f * (roll() - 0.5f) > 0;
          if (glad && easy(m)) { begin(n, GREET, 1.6f + roll(), m); begin(m, GREET, 2.7f, n); }
          else { like_not(n, m, 0.03f); if (easy(m)) begin(m, SPACE, 2, n); done(n); }
        }
        break;
      case GREET: {  // nose to nose, little nudges
        ex = p->x; ey = p->y; looks = true;
        float r = room(n, m) * (0.9f + 0.14f * sinf(o.age * 7 + n * 2));
        steer(n, p->x - dx / d * r, p->y - dy / d * r, 3, 6, dt);
        if (o.left <= 0) {
          like(n, m, 0.04f); good(n, 2); good(m, 2); o.lonely *= 0.4f; orb[m].lonely *= 0.4f;
          float r = roll();
          if (r < 0.3f * (e + 0.6f)) invite(n, m, TAG, RUN, 4 + 3 * roll());
          else if (r < 0.65f && bond[pair(n, m)] > 0) invite(n, m, DANCE, DANCE, 3 + 3 * roll());
          else done(n);
        }
        break;
      }
      case FOLLOW:
        ex = p->x; ey = p->y; looks = true;
        if (off && d > 4.4f) steer(n, p->x - dx / d * 3.6f, p->y - dy / d * 3.6f, quick * 1.2f, 2.8f, dt); else steer(n, o.x, o.y, 1, 3, dt);
        like(n, m, 0.002f * dt);
        if (p->act == NAP) done(n);
        break;
      case TAG:
        ex = p->x; ey = p->y; looks = true;
        if (o.age > 0.35f) steer(n, p->x + p->vx * 0.1f, p->y + p->vy * 0.1f, fast * 1.12f, 5.5f, dt);
        if (d < room(n, m) * 1.02f && o.age > 0.5f) {  // got it. Now the other one is it
          o.wobble = 0.5f; orb[m].wobble = 0.9f; burst((o.x + p->x) / 2, (o.y + p->y) / 2, 3); like(n, m, 0.02f); good(n, 1.2f);
          float time = o.left;
          o.vx = -dx / d * 7; o.vy = -dy / d * 7;
          if (time > 1.2f && orb[m].spark > 0.15f) { begin(n, RUN, time, m); begin(m, TAG, time, n); } else done(n);
        } else if (o.spark < 0.1f) done(n);
        break;
      case RUN: {  // it swerves, stays out of corners, and waits up when it's far ahead
        float side = o.spin * (0.8f + 0.6f * sinf(o.age * 3.6f)), ax = -dx / d - dy / d * side * 0.7f + (7.5f - o.x) * 0.17f, ay = -dy / d + dx / d * side * 0.7f + (7.5f - o.y) * 0.17f, a = hypotf(ax, ay) + 0.01f;
        steer(n, o.x + ax / a * 5, o.y + ay / a * 5, fast * (d > 7 ? 0.45f : 0.95f), 6, dt);
        if (d > 6) { ex = p->x; ey = p->y; } else { ex = o.x + ax * 5; ey = o.y + ay * 5; }
        looks = true;
        break;
      }
      case DANCE: {  // around each other
        float mx = (o.x + p->x) / 2, my = (o.y + p->y) / 2, turn = n < m ? o.spin : p->spin, a = atan2f(o.y - my, o.x - mx) + turn * 0.6f, r = room(n, m) * (0.62f + 0.14f * sinf(o.age * 2.4f));
        mx += (7.5f - mx) * 0.25f; my += (7.5f - my) * 0.25f;
        steer(n, mx + cosf(a) * r, my + sinf(a) * r, (4 + 4 * e) * go, 5, dt);
        ex = p->x; ey = p->y; looks = true;
        like(n, m, 0.003f * dt); o.joy = fminf(1, o.joy + dt * 0.045f); o.lonely = clamp01(o.lonely - dt * 0.1f);
        break;
      }
      case SPACE:
        steer(n, o.x - dx / d * 4 + (7.5f - o.x) * 0.25f, o.y - dy / d * 4 + (7.5f - o.y) * 0.25f, d < 6 ? quick : 0.4f, 3, dt);
        if (d < 6) { ex = o.x - dx; ey = o.y - dy; } else { ex = p->x; ey = p->y; }
        looks = true;
        break;
      case NAP:
        if (off) steer(n, o.tx, o.ty, quick * 0.7f, 2.2f, dt);
        ex = o.x; ey = o.y + 4; looks = true;
        break;
      case SNACK: {
        int k = nearestCrumb(n);
        if (k < 0) break;
        Crumb& c = crumb[k];
        float cx = c.x - o.x, cy = c.y - o.y, far = hypotf(cx, cy);
        ex = c.x; ey = c.y; looks = true;
        if (off) steer(n, c.x, c.y, fast * (0.75f + 0.4f * b), 5, dt);
        if (far < size(n) * 0.75f) {
          c.there = false; o.full = 1; o.wobble = 0.6f; o.spark = clamp01(o.spark + 0.25f); o.bored *= 0.5f; o.shy = 0; good(n, 6);
          burst(c.x, c.y, 4);
          for (int q = 0; q < set.count; q++) if (q != n && orb[q].act == SNACK && apart(n, q) < 4) { like_not(n, q, 0.04f); orb[n].joy += 0.12f; upset(q, 0.35f); }  // that one was mine
          if (b < 0.45f) { spot(n); begin(n, WANDER, 2); o.wind = 0; } else begin(n, IDLE, 0.8f);  // shy ones grab it and go
        }
        break;
      }
      case WATCH: {
        int k = p ? -1 : nearestCrumb(n);
        if (k >= 0) {  // creeps closer, and back again
          float cx = crumb[k].x - o.x, cy = crumb[k].y - o.y, far = hypotf(cx, cy) + 0.01f, keep = 4.6f - 1.2f * clamp01(o.age / 4) + 0.7f * sinf(o.age * 2.1f);
          ex = crumb[k].x; ey = crumb[k].y;
          steer(n, crumb[k].x - cx / far * keep, crumb[k].y - cy / far * keep, quick * 0.8f, 4, dt);
        } else { if (p) { ex = p->x; ey = p->y; } steer(n, o.x, o.y, 1, 3, dt); }
        looks = true;
        break;
      }
      case STARTLED: {
        if (p) { o.fromX = p->x; o.fromY = p->y; }
        float sx = o.x - o.fromX, sy = o.y - o.fromY, s = hypotf(sx, sy) + 0.01f;
        ex = o.fromX; ey = o.fromY; looks = true;
        steer(n, o.x + sx / s * 2, o.y + sy / s * 2, s < 6 ? quick : 0.2f, 2.5f, dt);
        break;
      }
      case CURIOUS: {  // around the ball at a distance, a bit closer every time
        if (!set.toy) { done(n); break; }
        float cx = ball.x - o.x, cy = ball.y - o.y, keep = 5.2f - 4 * used[n] + 0.8f * sinf(o.age * 1.7f), a = atan2f(-cy, -cx) + 0.35f * o.spin;
        if (off) steer(n, ball.x + cosf(a) * keep, ball.y + sinf(a) * keep, quick * (fmodf(o.age, 1.4f) < 0.7f ? 0.9f : 0.15f), 3.5f, dt);
        ex = ball.x; ey = ball.y; looks = true;
        break;
      }
      case PLAY: {  // gets behind the ball and knocks it to a friend who's playing too, or back into the open
        if (!set.toy) { done(n); break; }
        float aimX = 7.5f, aimY = 7.5f;
        for (int q = 0; q < set.count; q++) if (q != n && orb[q].act == PLAY) { aimX = orb[q].x; aimY = orb[q].y; }
        float gx = aimX - ball.x, gy = aimY - ball.y, g = hypotf(gx, gy);
        if (g < 1.5f) { gx = ball.x - o.x; gy = ball.y - o.y; g = hypotf(gx, gy); }  // it's there already, so just go for it
        gx /= g + 0.01f; gy /= g + 0.01f;
        float bx = ball.x - o.x, by = ball.y - o.y, far = hypotf(bx, by) + 0.01f, lined = (bx * gx + by * gy) / far;
        ex = ball.x; ey = ball.y; looks = true;
        if (off) {
          if (lined > 0.6f || o.age > 9) steer(n, ball.x + gx * 2, ball.y + gy * 2, fast, 5, dt);
          else {  // around it, not through it
            float side = bx * gy - by * gx > 0 ? -1 : 1, r = size(n) + 1.9f;
            steer(n, ball.x - gx * r + gy * side * r * 0.8f * (lined < -0.2f), ball.y - gy * r - gx * side * r * 0.8f * (lined < -0.2f), fast * 0.8f, 5, dt);
          }
        }
        if (o.spark < 0.1f) done(n);
        break;
      }
    }
    // With nothing to look at, it looks around: at the others, a corner, or at you
    if (!looks) {
      if ((o.glance -= dt) <= 0) { o.glance = 0.5f + 1.8f * roll(); o.tx = 15 * roll(); o.ty = 15 * roll(); if (set.count > 1 && roll() < 0.5f) { int q = (n + 1 + (int)(roll() * (set.count - 1.01f))) % set.count; o.tx = orb[q].x; o.ty = orb[q].y; } else if (roll() < 0.4f) { o.tx = o.x; o.ty = o.y; } }
      ex = o.tx; ey = o.ty;
    }
    float turn = 1 - expf(-dt * (o.act == NAP ? 2 : 9));
    o.eyeX += (ex - o.eyeX) * turn; o.eyeY += (ey - o.eyeY) * turn;
    bool settled = o.act == NAP && hypotf(o.tx - o.x, o.ty - o.y) < 1.2f;
    o.dim += ((settled ? 1 : 0) - o.dim) * (1 - expf(-dt * (settled ? 1.1f : 3)));
    float here = o.act == HELLO && o.age > 0.9f && o.left > 0.5f && hypotf(o.x - 7.5f, o.y - 7.5f) < 2 ? 1 : 0;
    o.near += (here - o.near) * (1 - expf(-dt * 3.5f));
    o.wobble *= expf(-dt * 2.6f); o.full *= expf(-dt * 1.1f);
  }

  void step(float dt, bool bedtime) {
    if (!ready) start();
    night = bedtime;
    ages();
    if (dt <= 0) return;
    for (auto& c : crumb) if (c.there && (c.age += dt) > 90) c.there = false;
    for (int n = 0; n < set.count; n++) {
      if (orb[n].with >= set.count) begin(n, IDLE, 0.5f);  // it was taken out
      live(n, dt);
    }
    for (int a = 0; a < set.count; a++) for (int b = a + 1; b < set.count; b++) {  // they're soft, but can't share a place
      Orb &o = orb[a], &p = orb[b];
      float dx = p.x - o.x, dy = p.y - o.y, d = hypotf(dx, dy) + 0.01f, in = room(a, b) * 0.9f - d;
      if (in <= 0) continue;
      dx /= d; dy /= d;
      float hit = (o.vx - p.vx) * dx + (o.vy - p.vy) * dy, push = fminf(1, dt * 14) * in * 0.5f;
      o.x -= dx * push; o.y -= dy * push; p.x += dx * push; p.y += dy * push;
      if (hit > 0) { o.vx -= dx * hit * 0.7f; o.vy -= dy * hit * 0.7f; p.vx += dx * hit * 0.7f; p.vy += dy * hit * 0.7f; }
      if (hit > 5) {
        o.wobble = fmaxf(o.wobble, fminf(1, hit / 13)); p.wobble = fmaxf(p.wobble, fminf(1, hit / 13));
        for (int n : {a, b}) if (orb[n].act == NAP && hit > 6) { begin(n, STARTLED, 1.2f, a + b - n); like_not(a, b, 0.05f); }  // rude
      }
    }
    for (int a = 0; a < set.count; a++) for (int b = a + 1; b < set.count; b++) { float& v = bond[pair(a, b)]; v += (fmaxf(-0.8f, fminf(0.9f, match(a, b))) - v) * dt / 500; }
    if (set.toy) moveBall(dt);
    trailAge += dt;
    bool mark = trailAge >= TRAIL_STEP;
    if (mark) trailAge = fmodf(trailAge, TRAIL_STEP);
    for (int n = 0; n < set.count; n++) {
      Orb& o = orb[n];
      o.x += o.vx * dt; o.y += o.vy * dt;
      float in = 0.6f + size(n) * 0.6f;
      for (int k = 0; k < 2; k++) {
        float &p = k ? o.y : o.x, &v = k ? o.vy : o.vx;
        if (p < in) { p = in; if (v < -7) o.wobble = fmaxf(o.wobble, 0.8f); v = fabsf(v) * 0.5f; }
        if (p > 15 - in) { p = 15 - in; if (v > 7) o.wobble = fmaxf(o.wobble, 0.8f); v = -fabsf(v) * 0.5f; }
      }
      if (mark) { memmove(o.trail[1], o.trail[0], sizeof o.trail - sizeof o.trail[0]); o.trail[0][0] = o.x; o.trail[0][1] = o.y; }
    }
    for (auto& b : bits) if (b.life > 0) { b.x += b.vx * dt; b.y += b.vy * dt; b.vx *= expf(-dt * 3); b.vy *= expf(-dt * 3); b.life -= dt * 2; }
  }

  void moveBall(float dt) {
    ball.since += dt;
    for (int n = 0; n < set.count; n++) {
      Orb& o = orb[n];
      float dx = ball.x - o.x, dy = ball.y - o.y, d = hypotf(dx, dy) + 0.01f, in = 0.85f + size(n) * 0.85f - d;
      if (in <= 0) continue;
      dx /= d; dy /= d; ball.x += dx * in; ball.y += dy * in;
      float hit = (o.vx - ball.vx) * dx + (o.vy - ball.vy) * dy;
      if (hit <= 0) continue;
      bool playing = o.act == PLAY;
      float kick = hit * (playing ? 1.35f : 1.1f) + (playing ? 2.5f : 0);
      ball.vx += dx * kick; ball.vy += dy * kick; o.vx -= dx * hit * 0.35f; o.vy -= dy * hit * 0.35f;
      o.wobble = fmaxf(o.wobble, fminf(0.7f, hit / 14));
      if (o.act == NAP && hit > 4) { begin(n, STARTLED, 1); o.fromX = ball.x; o.fromY = ball.y; upset(n, 0.35f); }
      if (playing && hit > 2) {
        o.wind = 0.25f + 0.4f * roll(); o.bored = clamp01(o.bored - 0.06f); good(n, 0.7f);
        if (ball.by >= 0 && ball.by != n && ball.since < 4 && orb[ball.by].act == PLAY) { like(n, ball.by, 0.02f); good(ball.by, 0.5f); }  // a pass
        ball.by = n; ball.since = 0;
      }
    }
    float speed = hypotf(ball.vx, ball.vy), drag = expf(-dt * 0.55f);
    if (speed > 17) { ball.vx *= 17 / speed; ball.vy *= 17 / speed; }
    ball.x += ball.vx * dt; ball.y += ball.vy * dt; ball.vx *= drag; ball.vy *= drag; ball.roll = fmodf(ball.roll + speed * dt * 0.8f, 2 * (float)M_PI);
    if (ball.x < 1) { ball.x = 1; ball.vx = fabsf(ball.vx) * 0.85f; }
    if (ball.x > 14) { ball.x = 14; ball.vx = -fabsf(ball.vx) * 0.85f; }
    if (ball.y < 1) { ball.y = 1; ball.vy = fabsf(ball.vy) * 0.85f; }
    if (ball.y > 14) { ball.y = 14; ball.vy = -fabsf(ball.vy) * 0.85f; }
  }

  // For the demo: everyone awake and in the mood, and a crumb where nobody is
  void perform() {
    if (!ready) start();
    for (int n = 0; n < set.count; n++) { orb[n].spark = 0.95f; orb[n].bored = 0.6f; orb[n].joy = 0.3f; orb[n].dim = 0; begin(n, IDLE, 0.4f + 0.8f * roll()); }
    for (auto& c : crumb) c.there = false;
  }
  void treat() {
    float best = -1, x = 7.5f, y = 7.5f;
    for (int k = 0; k < 12; k++) {
      float a = 2.5f + 10 * roll(), b = 2.5f + 10 * roll(), d = 99;
      for (int n = 0; n < set.count; n++) d = fminf(d, hypotf(orb[n].x - a, orb[n].y - b));
      if (d > best) { best = d; x = a; y = b; }
    }
    bool toy = set.toy; set.toy = 0; feed(x, y); set.toy = toy;  // a crumb, not a kick
  }

  // Only the LEDs around a spot, since the rest stay dark anyway
  template <class F> static void around(float x, float y, float r, F f) {
    int x0 = (int)fmaxf(0, ceilf(x - r)), x1 = (int)fminf(N - 1, floorf(x + r)), y0 = (int)fmaxf(0, ceilf(y - r)), y1 = (int)fminf(N - 1, floorf(y + r));
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) f(j * N + i, i - x, j - y);
  }
  void draw(float (*rgb)[3], float f, double t) const {
    for (int k = 0; k < CRUMBS; k++) if (crumb[k].there) {
      const Crumb& c = crumb[k];
      float v = f * clamp01(c.age * 4) * clamp01((90 - c.age) / 4) * (0.75f + 0.25f * sinf(c.age * 5));
      around(c.x, c.y, 2.5f, [&](int i, float dx, float dy) { float g = v * expf(-(dx * dx + dy * dy) * 1.1f); rgb[i][0] += g; rgb[i][1] += g * 0.68f; rgb[i][2] += g * 0.2f; });
    }
    if (set.toy) around(ball.x, ball.y, 2.5f, [&](int i, float dx, float dy) {  // small, white and sharp, with a dark stripe that shows it rolling
      float d = hypotf(dx, dy), v = f * clamp01(1.45f - d) * (1 - 0.6f * clamp01(1 - fabsf(dx * cosf(ball.roll) + dy * sinf(ball.roll) - 0.5f) * 1.6f));
      rgb[i][0] += v * 0.86f; rgb[i][1] += v; rgb[i][2] += v * 0.68f;
    });
    for (int n = 0; n < set.count; n++) {
      const Orb& o = orb[n];
      float up = o.act == NAP ? 0 : clamp01((o.joy - 0.38f) * 5), down = o.act == NAP ? 0 : clamp01((-0.3f - o.joy) * 4), buzz = o.act == NAP ? 0 : clamp01((o.thrill - 0.6f) * 4);
      float hop = fabsf(sinf((float)fmod(t * 4.4 + n * 1.3, 2 * M_PI)));  // happy ones bounce
      float c[3], speed = hypotf(o.vx, o.vy);
      for (int k = 0; k < 3; k++) c[k] = set.one[n].rgb[k] / 255.0f;
      if (c[0] + c[1] + c[2] > 2.99f) { c[0] = 0.86f; c[2] = 0.68f; }  // white, as measured on this panel
      float dim = o.dim * (night ? 0.35f : 1), glow = (1 - 0.55f * dim)  /* night mode dims the whole panel already */ * (1 + 0.35f * o.full), breath = sinf(fmodf(o.breath, 2 * (float)M_PI));
      glow *= (1 - 0.6f * down) * (1 + buzz * (0.1f + 0.45f * sinf((float)fmod(t * 23 + n * 2, 2 * M_PI)) * sinf((float)fmod(t * 9.1, 2 * M_PI))));  // grumpy ones go dim, excited ones flicker
      if (set.tail) {
        int links = set.tail == 1 ? 5 : TRAIL - 1;
        float strong = 0.5f * clamp01((speed - 0.8f) / 4) * glow * f;
        if (strong > 0.01f) {
          float tail[PIXELS] = {};
          for (int k = 1; k <= links; k++) {
            float q = 1 - (float)k / (links + 1), w = size(n) * (0.35f + 0.5f * q);
            around(o.trail[k][0], o.trail[k][1], w * 2, [&](int i, float dx, float dy) { tail[i] = fmaxf(tail[i], q * expf(-(dx * dx + dy * dy) / (w * w))); });
          }
          for (int i = 0; i < PIXELS; i++) if (tail[i] > 0) for (int k = 0; k < 3; k++) rgb[i][k] += strong * tail[i] * c[k];
        }
      }
      // The body stretches when it's fast, wobbles like jelly when it's bumped, and leans toward what it looks at
      float ux = speed > 0.3f ? o.vx / speed : 1, uy = speed > 0.3f ? o.vy / speed : 0;
      float shake = o.wobble * 0.32f * sinf((float)fmod(t * 25 + n, 2 * M_PI)), reach = 1 + fminf(0.42f, speed * 0.03f) + shake;
      float r = size(n) * (1 + (o.act == NAP ? 0.09f : 0.05f) * breath) * (1 + 0.55f * o.near) * (1 + 0.16f * o.full) * (1 - 0.1f * o.dim);
      float lx = o.eyeX - o.x, ly = o.eyeY - o.y, far = hypotf(lx, ly), lean = r * 0.42f * clamp01(far / 3) * (1 - o.dim); lx *= lean / (far + 0.01f); ly *= lean / (far + 0.01f);
      float back = o.wind > 0 && o.act != IDLE && o.act != NAP ? 0.3f * clamp01(o.age * 5) : 0;  // it leans back before it sets off
      float x = o.x - lx * back, y = o.y - ly * back - up * (1.9f * hop - 0.7f) + down * 0.5f, squash = 1 + 0.38f * down - 0.3f * up * (hop - 0.45f), hot = 0.55f * c[2] * (1 - o.dim);  // a white middle would turn red pink
      around(x, y, r * 2.6f + 1, [&](int i, float dx, float dy) {
        float px = dx, py = dy; dx /= squash; dy *= squash;  // heavy ones sag
        float along = (dx * ux + dy * uy) / (r * reach), across = (dx * -uy + dy * ux) * reach / r, q = along * along + across * across;
        if (q > 9) return;
        float body = 0.42f * clamp01(1.5f - q * 0.85f) + 0.09f * expf(-q * 0.5f), gx = (px - lx) / (r * 0.52f), gy = (py - ly) / (r * 0.52f), core = expf(-(gx * gx + gy * gy));
        for (int k = 0; k < 3; k++) rgb[i][k] += f * glow * (c[k] * (body + (0.75f - 0.45f * dim) * core) + hot * core * (1 - c[k]) * 0.6f);
      });
    }
    for (auto& b : bits) if (b.life > 0) around(b.x, b.y, 2, [&](int i, float dx, float dy) { float g = f * 0.6f * b.life * expf(-(dx * dx + dy * dy) * 1.6f); rgb[i][0] += g; rgb[i][1] += g * 0.7f; rgb[i][2] += g * 0.35f; });
  }

  // New orbs, all by chance. Their colors are far apart, so they're easy to tell from each other.
  TankSetup before;
  bool canUndo = false;
  void undo() { if (canUndo) { set = before; canUndo = false; start(); } }
  void remember() { keep(0); before = set; canUndo = true; }
  void surprise() {
    remember();
    static const uint8_t PALETTE[8][3] = {{255, 0, 0}, {255, 60, 0}, {255, 150, 0}, {0, 210, 20}, {0, 140, 255}, {0, 20, 255}, {110, 0, 255}, {255, 20, 110}};
    int from = (int)(roll() * 7.99f), apart = roll() < 0.5f ? 3 : 2;
    for (int n = 0; n < 3; n++) {
      auto& o = set.one[n];
      memcpy(o.rgb, PALETTE[(from + n * apart) % 8], 3);
      o.size = 10 + 90 * roll(); o.bold = 100 * roll(); o.lively = 100 * roll(); o.social = 100 * roll();
      set.bond[n] = -10 + (int)(30 * roll());
      memset(set.name[n], 0, sizeof set.name[n]);
      fresh(n);  // they start out as babies
    }
    start();
  }
  bool keep(int least) {  // copies their feelings into what's saved. True once they've changed enough to be worth it
    if (!ready) return false;
    float most = 0;
    auto put = [&](float v, uint8_t& to, bool write) { float d = fabsf(v - to); if (d > most) most = d; if (write) to = v < 0 ? 0 : v > 100 ? 100 : (uint8_t)lroundf(v); };
    auto all = [&](bool write) { for (int n = 0; n < 3; n++) { put(used[n] * 100, set.used[n], write); for (int k = 0; k < 9; k++) put(haunt[n][k], set.haunt[n][k], write); for (int k = 0; k < 4; k++) put(hours[n][k], set.hours[n][k], write); } };
    all(false);
    bool more = most >= least;
    for (int k = 0; k < 3; k++) if (fabsf(bond[k] * 100 - set.bond[k]) >= least) more = true;
    if (more) all(true);
    if (more) for (int k = 0; k < 3; k++) set.bond[k] = (int8_t)lroundf(bond[k] * 100);
    return more;
  }
};
