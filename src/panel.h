// Sends the picture to the real 16x16 WS2812B panel.
#pragma once
#include <driver/rmt_encoder.h>
#include <driver/rmt_tx.h>
#include <string.h>

#include "displays.h"

// How the panel is mounted and wired. The panel test on the web page sets these.
struct Layout {
  uint8_t turns = 0;      // quarter turns
  bool mirror = false;
  bool zigzag = true;     // every other row runs backwards, as on most of these panels
  bool redFirst = false;  // most WS2812B LEDs take green first

  int pack() const { return turns | mirror << 2 | zigzag << 3 | redFirst << 4; }
  static Layout unpack(int v) {
    Layout l;
    l.turns = v & 3; l.mirror = v & 4; l.zigzag = v & 8; l.redFirst = v & 16;
    return l;
  }
  // Which LED along the wire shows the picture's pixel x, y (from the front, 0,0 is the top left)
  int led(int x, int y) const {
    if (mirror) x = N - 1 - x;
    for (int i = 0; i < turns; i++) { int old = x; x = N - 1 - y; y = old; }
    return y * N + (zigzag && y % 2 ? N - 1 - x : x);
  }
};

// A white arrow pointing up, red top left, green top right, blue bottom left. Dim, about a quarter amp.
inline void drawTest(uint8_t* rgb) {
  static const char* ROWS[N] = {
    "RRR..........GGG", "RRR....WW....GGG", "RRR...WWWW...GGG", ".....WWWWWW.....",
    "....WWWWWWWW....", "...WWWWWWWWWW...", "......WWWW......", "......WWWW......",
    "......WWWW......", "......WWWW......", "......WWWW......", "......WWWW......",
    "......WWWW......", "BBB...WWWW......", "BBB.............", "BBB............."};
  for (int i = 0; i < PIXELS; i++) {
    char c = ROWS[i / N][i % N];
    rgb[i * 3] = c == 'R' ? 36 : c == 'W' ? 18 : 0;
    rgb[i * 3 + 1] = c == 'G' ? 36 : c == 'W' ? 18 : 0;
    rgb[i * 3 + 2] = c == 'B' ? 36 : c == 'W' ? 18 : 0;
  }
}

class Panel {
 public:
  Layout layout;
  float amps = 0;  // estimate of what the LEDs are drawing

  bool begin(int pin) {
    rmt_tx_channel_config_t channel = {};
    channel.gpio_num = (gpio_num_t)pin;
    channel.clk_src = RMT_CLK_SRC_DEFAULT;
    channel.resolution_hz = 10000000;    // 0.1 microsecond steps
    channel.mem_block_symbols = 1024;    // DMA buffer, so WiFi interrupts can't starve the LEDs and cause flicker
    channel.trans_queue_depth = 1;
    channel.flags.with_dma = true;
    if (rmt_new_tx_channel(&channel, &tx) != ESP_OK) return false;

    // Pulse lengths inside the WS2812B limits: a 0 is high for 0.22 to 0.38 us, a 1 for 0.58 to 1 us
    rmt_bytes_encoder_config_t bits = {};
    bits.bit0.level0 = 1; bits.bit0.duration0 = 3; bits.bit0.level1 = 0; bits.bit0.duration1 = 9;
    bits.bit1.level0 = 1; bits.bit1.duration0 = 9; bits.bit1.level1 = 0; bits.bit1.duration1 = 3;
    bits.flags.msb_first = 1;
    if (rmt_new_bytes_encoder(&bits, &encoder) != ESP_OK || rmt_enable(tx) != ESP_OK) return false;
    ready = true;
    return true;
  }

  // Give it a null picture for all black. Returns false if the LEDs were still busy or missing.
  bool show(const uint8_t* rgb) {
    amps = 0;
    if (!ready || rmt_tx_wait_all_done(tx, 0) != ESP_OK) return false;  // the last picture is still going out
    memset(wire, 0, sizeof wire);
    if (rgb) {
      // The last stop before the LEDs: whatever drew this picture, it can't go over the power limit.
      uint32_t sum = 0;
      for (int i = 0; i < PIXELS * 3; i++) sum += rgb[i];
      float want = sum / 255.0f * AMP_PER_CHANNEL, cut = want > LED_AMP_LIMIT ? LED_AMP_LIMIT / want : 1;
      amps = want * cut;
      for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        const uint8_t* p = rgb + (y * N + x) * 3;
        uint8_t* w = wire + layout.led(x, y) * 3;
        w[layout.redFirst ? 0 : 1] = p[0] * cut;
        w[layout.redFirst ? 1 : 0] = p[1] * cut;
        w[2] = p[2] * cut;
      }
    }
    // Takes about 8 ms in the background. Pictures are 33 ms apart, which leaves the 0.28 ms pause the LEDs need.
    rmt_transmit_config_t once = {};
    return rmt_transmit(tx, encoder, wire, sizeof wire, &once) == ESP_OK;
  }

  // Waits for the last picture, then for this one to get there
  void showNow(const uint8_t* rgb) {
    if (!ready) return;
    rmt_tx_wait_all_done(tx, 20);
    show(rgb);
    rmt_tx_wait_all_done(tx, 20);
    delay(1);  // the pause that makes the LEDs show it
  }

 private:
  rmt_channel_handle_t tx = nullptr;
  rmt_encoder_handle_t encoder = nullptr;
  bool ready = false;
  uint8_t wire[PIXELS * 3];  // must stay put while it is being sent
};
