// Where the sun and moon are, worked out from the time and place. Good to a few minutes for the sun
// and a few hours for the moon's phase, which is finer than the panel can show.
#pragma once
#include <math.h>
#include <stdint.h>

struct SunTimes { double rise, set; };  // seconds since 1970, UTC

inline double degSin(double d) { return sin(d * M_PI / 180); }
inline double degCos(double d) { return cos(d * M_PI / 180); }
inline double turn360(double d) { d = fmod(d, 360); return d < 0 ? d + 360 : d; }

// Sunrise and sunset for the day whose solar noon is nearest to the given time
inline SunTimes sunTimes(double utc, double latitude, double longitude) {
  double offset = 43200 - longitude * 240;  // solar noon, in seconds after midnight UTC
  double noon = floor((utc - offset) / 86400 + 0.5) * 86400 + offset;
  double n = noon / 86400 - 10957.5;  // days since the start of 2000
  double M = turn360(357.529 + 0.98560028 * n), L = turn360(280.459 + 0.98564736 * n);
  double ecliptic = L + 1.915 * degSin(M) + 0.020 * degSin(2 * M), tilt = 23.439 - 0.00000036 * n;
  double right = atan2(degCos(tilt) * degSin(ecliptic), degCos(ecliptic)) * 180 / M_PI;
  double late = L - turn360(right);  // how far the sun runs ahead of the clock, in degrees
  if (late > 180) late -= 360;
  if (late < -180) late += 360;
  noon -= late * 240;
  double lift = asin(degSin(tilt) * degSin(ecliptic)) * 180 / M_PI;
  double c = (degSin(-0.833) - degSin(latitude) * degSin(lift)) / (degCos(latitude) * degCos(lift));
  double half = acos(c < -1 ? -1 : c > 1 ? 1 : c) * 180 / M_PI * 240;
  return {noon - half, noon + half};
}

// The moon's phase in degrees: 0 new, 90 first quarter, 180 full, 270 last quarter
inline double moonPhase(double utc) {
  double n = utc / 86400 - 10957.5;
  double D = 297.8502 + 12.19074912 * n, M = 357.5291 + 0.98560028 * n, m = 134.9634 + 13.06499295 * n;
  return turn360(D + 6.289 * degSin(m) - 2.100 * degSin(M) + 1.274 * degSin(2 * D - m) + 0.658 * degSin(2 * D) +
                 0.214 * degSin(2 * m) + 0.110 * degSin(D));
}

// The next time the phase reaches a number of degrees
inline double nextPhase(double utc, double degrees) {
  double at = utc + turn360(degrees - moonPhase(utc)) / 360 * 29.530589 * 86400;
  for (int i = 0; i < 5; i++) {
    double off = turn360(degrees - moonPhase(at) + 180) - 180;
    at += off / 360 * 29.530589 * 86400;
  }
  return at;
}
