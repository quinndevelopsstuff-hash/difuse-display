// Stand-ins
#pragma once
inline int esp_get_free_heap_size() { return 123456; }
inline int esp_get_minimum_free_heap_size() { return 100000; }
inline int esp_reset_reason() { return 1; }
