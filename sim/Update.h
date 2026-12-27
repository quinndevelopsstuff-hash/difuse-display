// Stand-in: touch /tmp/update to play a pretend update, one 4 KB piece every 50 ms
#pragma once
#include <cstdio>
#include <functional>
#include <thread>
#include "Arduino.h"
#include "HomeSpan.h"
struct UpdateClass {
  UpdateClass& onProgress(std::function<void(size_t, size_t)> f) {
    std::thread([f] {
      for (;;) {
        delay(200);
        if (remove("/tmp/update")) continue;
        const size_t size = 1310720;
        for (size_t got = 0; got <= size; got += 4096) { f(got, size); delay(50); }
      }
    }).detach();
    return *this;
  }
};
inline UpdateClass Update;
