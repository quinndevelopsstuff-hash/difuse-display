#pragma once
#include <random>
inline uint32_t esp_random(){static std::random_device d;return d();}
