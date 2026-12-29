// The demo: a reel to film. Every display gets cued to its best moment. Times are in seconds from the first light.
#pragma once

enum Do { WAKE, SHOW, SKIP_TO, BLINK, KIND, EXPLORE, CRUMB, BALL, STRIKE, REACT, SLEEP_NOW, THE_END };
struct Cue { float at; Do what; int a; };

constexpr float DEMO_DARK = 10;  // dark first, so there's time to switch to the camera

// KIND: 0 and 1 are two characters that aren't yours, -1 is yours. SKIP_TO jumps ahead inside a display, in tenths of a second.
constexpr Cue DEMO_SHORT[] = {
    {0, WAKE, 0}, {4.6f, SHOW, EYES}, {7.4f, BLINK, 0}, {7.5f, KIND, 0}, {9.1f, BLINK, 0}, {9.2f, KIND, 1}, {10.8f, BLINK, 0}, {10.9f, KIND, -1},
    {12, SHOW, HYPERSPACE}, {12.1f, SKIP_TO, 78}, {18, SHOW, ORBARIUM}, {19.4f, CRUMB, 0}, {21.4f, CRUMB, 0}, {24.6f, SHOW, FIREWORKS},
    {30.8f, SHOW, EYES}, {32.8f, REACT, WINK}, {36.6f, SLEEP_NOW, 0}, {41, THE_END, 0}};
constexpr Cue DEMO_FULL[] = {
    {0, WAKE, 0}, {7, SHOW, EYES}, {10.4f, BLINK, 0}, {10.5f, KIND, 0}, {12.6f, BLINK, 0}, {12.7f, KIND, 1}, {14.8f, BLINK, 0}, {14.9f, KIND, -1}, {16, EXPLORE, 0},
    {28, SHOW, ORBARIUM}, {30, CRUMB, 0}, {33.5f, CRUMB, 0}, {36, BALL, 0}, {43, SHOW, HYPERSPACE}, {43.1f, SKIP_TO, 55}, {55.5f, SHOW, NOVA}, {55.6f, SKIP_TO, 80},
    {68, SHOW, LIGHTNING}, {70, STRIKE, 0}, {72.6f, STRIKE, 0}, {75, SHOW, FIRE}, {80, SHOW, FIREWORKS}, {89.5f, SHOW, EYES}, {91.8f, REACT, WINK}, {95.8f, SLEEP_NOW, 0}, {100, THE_END, 0}};
