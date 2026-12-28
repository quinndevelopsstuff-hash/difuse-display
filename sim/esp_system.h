// Stand-ins
#pragma once
inline int esp_get_free_heap_size() { return 123456; }
inline int esp_get_minimum_free_heap_size() { return 100000; }
#include <stdlib.h>
#include <unistd.h>
inline int esp_reset_reason() { return getenv("RESTARTED") ? 3 : 1; }
inline void esp_restart() { setenv("RESTARTED", "1", 1); for (int i = 3; i < 256; i++) close(i); char me[300] = {}; if (readlink("/proc/self/exe", me, 299) > 0) execl(me, "difuse", (char*)nullptr); }  // starts itself again, like the board
