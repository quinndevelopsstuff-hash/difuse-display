// Stand-in: real updates only happen on the board
#pragma once
#include "Arduino.h"
#include <functional>
enum ota_error_t { OTA_AUTH_ERROR };
struct ArduinoOTAClass {
  void setHostname(const char*) {} void setMdnsEnabled(bool) {} void setPasswordHash(const char* h) { printf("UPDATES, hash of %d digits\n", (int)strlen(h)); }
  void onStart(std::function<void()>) {} void onError(std::function<void(ota_error_t)>) {} void begin() {} void handle() {}
};
inline ArduinoOTAClass ArduinoOTA;
