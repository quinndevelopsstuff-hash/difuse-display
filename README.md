# Difuse

A desk light with a 16x16 LED panel behind a smooth 3D-printed front. It runs on a Waveshare ESP32-S3-Zero, with a web page at `http://difuse.local` and updates over WiFi. It has 30 displays, including your own drawing, photos and text, a floodlight, an ambiance page for storms, candles, fire and fireflies, alarms, timers, a stopwatch and night mode.

## Update it

```
./update.sh
```

This pulls the newest code, builds it, sends it over WiFi, and waits until Difuse says the new version works. If a new version crashes before it has run for 20 seconds and joined WiFi, the board is meant to go back to the last good one.

## Put it on your phone

Open `http://difuse.local` in Safari, tap Share, then Add to Home Screen. It opens full screen with its own icon. It talks straight to the board, so it only works on your home WiFi.

The first time it joins WiFi, Difuse scrolls `difuse.local` across the panel until someone opens the page. To see it again, use Settings, About.

## Phone as the panel

No LED panel yet? Open `difuse.local/glow` on a phone, tap Start and put the phone in the case, facing the white front. It shows Difuse live while another phone controls it.

## Photos

In Displays, tap Draw, then Photos to add up to six. Your phone shrinks each one to 16x16 and sends only that, so the photo itself never leaves the phone.

## Text

In Displays, tap Draw, then Text to show a message of up to 60 letters, numbers and punctuation marks. A short one, like 44 or Hi, stands still and grows to nearly fill the panel. A longer one scrolls.

## Eyes

Two robot eyes that look around, blink, and now and then get happy, curious, sleepy or surprised. Every few seconds they melt together into a glowing orb, fly around the panel, open up small somewhere for a look, and come back. They use the color you pick. Settings, Character has six of them: robot, round, cat, cyclops, angry and sleepy. It can also light up the edge of the panel as a border.

They also cheer or droop when a game ends, and keep you company inside the ring of a timer.

The buttons under the brightness slider send a feeling, like love, mad, dizzy or cool. With Peek-a-boo on, the eyes sometimes pop up at the bottom of another display and duck back down. Not at night.

## Games

In Displays, tap Games. Three Cups, Stacker and Blocks run on Difuse itself, with your phone as the controller. Block Blast, 2048, Color memory, Flood, Color match and Lights out are there too. Ask Difuse answers yes or no questions.

## Hyperspace and Aquarium

The LEDs sit 0.4 inches behind the front, and these two play with that. Near things are bright, sharp and quick. Far ones are dim, soft and slow.

## Ant farm, City and Beat maker

The ants dig one new spot every 10 minutes or so, all day and night, and the farm is saved. In the City, windows turn on and off with the real time of day. Beat maker is in Games: your phone plays the sound, and Difuse lights up with it.

## Scuffle

A blue orb and an orange one that wander, chase, crash, sulk and make up. Orange starts most of the fights. Blue hits harder.

## Orbarium

One to three orbs that live on the panel. Each has energy, boredom and a need for company, a character you set, and feelings about the others that build up over time and survive a restart. Those decide what it does next: explore, play tag, dance, nap, or keep to itself. Tap the picture on its page to drop a crumb of light. Bold ones race for it, shy ones wait and watch. You can name them, throw in a ball, and raise one from a baby, which takes a week. Over time they pick a favorite place, friend and time of day. Happy ones bounce, grumpy ones sag and go dim, and excited ones flicker.

## Demo

Settings, LED panel, Demo plays a reel to film: a short one of about 35 seconds or the full one of about a minute and a half. The panel is dark for 10 seconds first, and again at the end. It ignores night mode, and afterwards everything goes back to how it was. A tap ends it.

## Lava lamp

Its page has ready-made looks, a color for the wax, the hot wax and the liquid, and sliders for the number of blobs, their size, the speed, the heat and the liquid's glow. The colors can also drift by themselves.

## Winter

A Christmas tree whose lights go on from the bottom to the star and then blink in four ways, and snow that piles up on the ground and melts again.

## Clock

Settings, Clock face switches between rings and digital numbers, with the hour on top and the minutes below. The seconds fill the edge, ticking or smooth, or stay off. Compact keeps only the minutes, in the middle, and shows the hour as a mark on the edge where an hour hand would point.

The Clock tab has up to 8 alarms, a stopwatch with laps, and up to 3 timers. They run on Difuse, so closing the page doesn't stop them, and they survive a restart. Each alarm and timer can end with a flash, a pulse, the eyes, fireworks or a sweep, in any color. Alarms can also be a sunrise that starts 10 minutes early. On the touch spot, any tap stops a timer. For an alarm, one tap snoozes for 9 minutes and two taps stop it. Alarms ignore night mode's brightness. There is no speaker, so don't make it your only alarm.

## Touch spot

Optional. Tape foil behind the circle on the back, run a wire from it to pin 12, and turn it on in Settings, Touch spot. Tap for the next display, tap twice for a feeling, hold to sleep.

## Updating

While an update comes in over WiFi, two eyes watch a bar fill up, then smile. The new version starts a moment later.

## Pi core

This display spins faster and turns from blue to red as a Raspberry Pi works harder. On the Pi, run this once:

```
./pi/install.sh
```

## First time

```
./setup.sh
pio run -t upload
```

Hold BOOT while plugging in the board, and press RESET afterwards. `setup.sh` saves your WiFi details and an update password in `src/secrets.h` and `ota.ini`. Git ignores both files, so they stay on your computer.

## Wiring

| Panel (DIN plug) | Board |
|---|---|
| Red, 5V | 5V |
| White, GND | GND |
| Green, DIN | 2 |

Power it from a USB-C charger, not a computer's USB port. The code limits the lit LEDs to 0.7 amps. Don't raise that without a different power setup. Tape the panel's spare red and black wires apart, since they are live.

## What's here

- `src/displays.h` draws every display. `panel.h` drives the LEDs, `page.h` is the web page, and `main.cpp` ties it together.
- `web/` has the page's icon, font (Outfit, under the SIL Open Font License) and manifest. Run `web/pack.py` after changing one.
- `case/` has the 3D-printed case: shell, back (lid) and stand. Print the stand at 100% infill.
- `sim/build.sh` runs the same code on a computer, without a board.

The sun and moon displays need a rough location, which you set on the web page under Settings, Location. It is saved on the board, not in this repo.

The storm, candle and fire can light the room instead of being something to look at. With "Ignore night mode" on, they keep their own color at night and use the Ambiance brightness slider. It has the same scale as the night brightness, so it can sit anywhere between night mode and your usual brightness.

The ambiance page can play thunder, rain, a fire and crickets through your phone. They are all real recordings, credited in [sounds/CREDITS.md](sounds/CREDITS.md).
