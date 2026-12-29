// A Christmas tree and falling snow.
#pragma once

struct Tree {
  float age = -1;  // since it came up. It starts dark, and the lights go on from the bottom to the star
  // The lights, along the string from the bottom to the top
  static constexpr int BULBS = 17;
  static constexpr uint8_t AT[BULBS][2] = {{2, 12}, {5, 12}, {9, 12}, {12, 12}, {11, 10}, {8, 10}, {4, 10}, {5, 8}, {9, 8}, {10, 7}, {7, 7}, {4, 7}, {6, 5}, {9, 5}, {9, 4}, {6, 4}, {7, 3}};
  static float noise(int i) { float v = sinf(i * 127.1f) * 43758.5f; return v - floorf(v); }

  void draw(float (*rgb)[3], float f, double t, float dt) {
    age = age < 0 ? 0 : age + dt;
    static const float HALF[11] = {.5f, 1.5f, 2.5f, 1.5f, 2.5f, 3.5f, 2.5f, 3.5f, 4.5f, 4.5f, 5.5f};  // three layers of branches, from row 2
    auto put = [&](int x, int y, float r, float g, float b) { if (x >= 0 && x < N && y >= 0 && y < N) { float* c = rgb[y * N + x]; c[0] += f * r; c[1] += f * g; c[2] += f * b; } };
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
      float side = fabsf(x - 7.5f);
      if (y >= 2 && y <= 12 && side <= HALF[y - 2]) {
        int row = y <= 4 ? y - 2 : y <= 7 ? y - 5 : y <= 10 ? y - 8 : y - 10;  // each layer is darkest under the one above it
        float v = 0.05f + 0.04f * row + 0.05f * (side > HALF[y - 2] - 1) + 0.025f * noise(y * N + x);
        put(x, y, v * 0.06f, v, v * 0.14f);
      } else if (y >= 13 && y <= 14 && side < 1) put(x, y, 0.13f, 0.045f, 0.005f);
      else if (y < 15) put(x, y, 0, 0.003f, 0.012f);
      if (y == 15) { float v = 0.13f + 0.05f * noise(x); put(x, y, v * 0.7f, v * 0.92f, v); }
    }
    for (int n = 0; n < 2; n++) for (int y = 13; y < 15; y++) for (int k = 0; k < 3; k++) {  // presents with a ribbon
      int x = (n ? 11 : 2) + k;
      if (k == 1) put(x, y, 0.5f, n ? 0.5f : 0.3f, n ? 0.4f : 0.02f); else if (n) put(x, y, 0.01f, 0.05f, 0.32f); else put(x, y, 0.32f, 0.008f, 0);
    }
    for (int n = 0; n < 5; n++) {  // a few flakes far behind it
      float y = (float)fmod(t * (0.9 + 0.25 * n) + n * 5.3, 19) - 2, x = (float)fmod(n * 3.9 + 0.7 + 0.6 * sin(t * 0.5 + n), 16);
      int cx = (int)lroundf(x), cy = (int)floorf(y); float part = y - cy;
      for (int k = 0; k < 2; k++) if (cy + k < 13 && (cy + k < 2 || cy + k > 12 || fabsf(cx - 7.5f) > HALF[cy + k - 2] + 0.5f)) { float v = 0.13f * (k ? part : 1 - part); put(cx, cy + k, v * 0.7f, v * 0.92f, v); }
    }
    // Four ways to blink, each for a while
    static const float BULB[5][3] = {{1, .02f, 0}, {1, .42f, .02f}, {.02f, .25f, 1}, {.05f, .9f, .12f}, {1, .04f, .5f}};
    float turn = (float)fmod(age / 9, 4), part = turn - (int)turn, blend = ease((part - 0.9f) / 0.1f);
    for (int b = 0; b < BULBS; b++) {
      float c[3] = {}, on = ease((age - 0.5f - b * 0.11f) / 0.15f);
      if (on <= 0) continue;
      for (int side = 0; side < 2; side++) {
        float share = side ? blend : 1 - blend, v = 1;
        if (share <= 0) continue;
        int mode = ((int)turn + side) % 4, hue = b % 5;
        float s = (float)fmod(t, 1000);
        if (mode == 0) { float k = sinf(s * (1.1f + noise(b)) + b * 2.4f); v = 0.35f + 0.65f * k * k; }        // each on its own
        if (mode == 1) { int step = (int)(s * 2.2f); hue = (b + 5000 - step) % 5; }                          // the colors walk up the tree
        if (mode == 2) v = 0.12f + 0.88f * ease(0.5f + 1.3f * sinf(s * 2.1f + (b & 1) * (float)M_PI));       // every other one
        if (mode == 3) { hue = 1; v = 0.3f + 0.7f * powf(0.5f + 0.5f * sinf(s * 2.4f - b * 0.75f), 4); }     // gold, in waves
        for (int k = 0; k < 3; k++) c[k] += share * v * BULB[hue][k];
      }
      int x = AT[b][0], y = AT[b][1];
      put(x, y, on * c[0], on * c[1], on * c[2]);
      for (int k = 0; k < 4; k++) put(x + (k == 0) - (k == 1), y + (k == 2) - (k == 3), on * c[0] * 0.13f, on * c[1] * 0.13f, on * c[2] * 0.13f);
    }
    float star = age - 0.7f - BULBS * 0.11f, lit = ease(star / 0.25f), flash = star > 0 ? expf(-star * 2.2f) : 0;
    float glint = powf(0.5f + 0.5f * sinf((float)fmod(t * 1.3, 2 * M_PI)), 6), reach = 1 + 0.5f * glint + 2.2f * flash;
    if (lit > 0) for (int y = 0; y < 5; y++) for (int x = 2; x < 14; x++) {
      float dx = x - 7.5f, dy = y - 0.9f, v = lit * (expf(-(dx * dx + dy * dy) / 0.9f) * 1.3f + 0.4f * expf(-dy * dy * 5 - dx * dx / (1.5f * reach * reach)) + (0.05f + 0.25f * flash) * expf(-(dx * dx + dy * dy) / (4 * reach)));
      put(x, y, v, v * 0.62f, v * 0.12f);
    }
  }
};

struct Snow {
  static constexpr int SMALL = 13, BIG = 2;
  struct Flake { float x, y, fall, size, turn, spin, phase; } flake[SMALL + BIG];
  float pile[N] = {}, wind = 0;
  bool ready = false, melting = false;
  uint32_t dice = 4711;
  float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (dice >> 8) / 16777216.0f; }
  void drop(int n, bool anywhere) {
    bool big = n >= SMALL;
    float near = big ? 0.7f + 0.3f * roll() : roll();  // near ones are bigger, brighter and faster
    flake[n] = {-1 + 17 * roll(), anywhere ? 15 * roll() : big ? -3 - 5 * roll() : -1 - 2 * roll(), big ? 1.7f + 0.4f * roll() : 1.6f + 1.9f * near, big ? 2.6f + 0.5f * roll() : 0.35f + 0.65f * near, 6 * roll(), (roll() - 0.5f) * 1.1f, 6 * roll()};
    if (big && !anywhere) for (int k = 0; k < 4; k++) {  // room between the big ones
      bool close = false;
      for (int m = SMALL; m < SMALL + BIG; m++) if (m != n && hypotf(flake[m].x - flake[n].x, flake[m].y - flake[n].y) < 8) close = true;
      if (!close) break;
      flake[n].x = 1 + 13 * roll(); flake[n].y -= 1.5f;
    }
  }
  void draw(float (*rgb)[3], float f, double t, float dt) {
    if (!ready) { ready = true; memset(pile, 0, sizeof pile); melting = false; for (int n = 0; n < SMALL + BIG; n++) drop(n, true); for (int n = SMALL; n < SMALL + BIG; n++) { flake[n].x = 4 + 7.0f * (n - SMALL); flake[n].y = 4 - 9.0f * (n - SMALL); } }
    float gust = sinf((float)fmod(t * 0.23, 2 * M_PI)) + 0.6f * sinf((float)fmod(t * 0.61 + 1, 2 * M_PI));  // calm, then a breeze from either side
    wind += (gust * fabsf(gust) * 0.9f - wind) * clamp01(dt * 0.8f);
    auto put = [&](int x, int y, float v) { if (x >= 0 && x < N && y >= 0 && y < N) { float* c = rgb[y * N + x]; c[0] += f * v * 0.66f; c[1] += f * v * 0.9f; c[2] += f * v; } };
    for (int i = 0; i < PIXELS; i++) { float v = 0.01f + 0.018f * (i / N) / N; rgb[i][1] += f * v * 0.22f; rgb[i][2] += f * v * 1.2f; }
    for (int n = 0; n < SMALL + BIG; n++) {
      Flake& k = flake[n];
      bool big = n >= SMALL;
      k.phase = fmodf(k.phase + dt * 1.3f, 2 * (float)M_PI);
      k.x += dt * (wind * (0.5f + 0.3f * k.fall) + 0.55f * sinf(k.phase)); k.y += dt * k.fall; k.turn += dt * (k.spin + wind * 0.15f);
      if (big) for (int m = SMALL; m < SMALL + BIG; m++) if (m != n && fabsf(flake[m].y - k.y) < 7 && fabsf(flake[m].x - k.x) < 7) k.x += dt * (k.x < flake[m].x ? -1.1f : 1.1f);  // they keep their distance
      if (k.x < -3) k.x += 21; else if (k.x > 18) k.x -= 21;
      int at = (int)lroundf(fmaxf(0, fminf(N - 1, k.x)));
      float ground = N - 0.4f - pile[at];
      if (k.y > ground + (big ? k.size * 0.6f : 0)) {
        if (k.x > -1 && k.x < N) for (int d = -2; d <= 2; d++) if (at + d >= 0 && at + d < N && !melting) pile[at + d] += (big ? 0.2f : 0.075f) * (3 - abs(d)) / 3;
        drop(n, false);
        continue;
      }
      if (!big) {
        int x0 = (int)floorf(k.x), y0 = (int)floorf(k.y); float px = k.x - x0, py = k.y - y0, v = 0.12f + 0.42f * k.size * k.size;
        put(x0, y0, v * (1 - px) * (1 - py)); put(x0 + 1, y0, v * px * (1 - py)); put(x0, y0 + 1, v * (1 - px) * py); put(x0 + 1, y0 + 1, v * px * py);
        continue;
      }
      int r = (int)ceilf(k.size) + 1, cx = (int)lroundf(k.x), cy = (int)lroundf(k.y);
      for (int y = cy - r; y <= cy + r; y++) for (int x = cx - r; x <= cx + r; x++) {  // six arms with little branches
        float dx = x - k.x, dy = y - k.y, d = hypotf(dx, dy), a = fmodf(atan2f(dy, dx) + k.turn, (float)M_PI / 3);
        if (a < 0) a += (float)M_PI / 3;
        a = fabsf(a - (float)M_PI / 6);  // 0 on an arm
        float off = d * sinf(a), arm = clamp01(1.05f - off * 1.7f) * clamp01(k.size + 0.5f - d), gap = d > 0.9f ? 1 : 0.8f;
        put(x, y, 0.75f * arm * gap);
      }
    }
    // What has landed stays a while, evens out, and melts once there's a lot of it
    float all = 0;
    for (float v : pile) all += v / N;
    if (all > 3) melting = true;
    if (all < 0.5f) melting = false;
    float was[N]; memcpy(was, pile, sizeof was);
    for (int x = 0; x < N; x++) {
      float left = was[x ? x - 1 : 0], right = was[x < N - 1 ? x + 1 : N - 1];
      pile[x] = fmaxf(0, pile[x] + (left + right - 2 * was[x]) * clamp01(dt * 0.25f) - (melting ? dt * 0.16f : 0));
      for (int y = N - 5; y < N; y++) {
        float in = clamp01(pile[x] - (N - 1 - y));
        if (in <= 0) continue;
        float top = clamp01(1.6f - (pile[x] - (N - 1 - y)) * 0.45f);
        put(x, y, in * (0.1f + 0.2f * top));
      }
    }
  }
};
