# Tideline GT (Sega Master System)

An original branching-route coastal racer. Its name, car, courses, artwork and tunes were made for this
project; nothing is taken from another game.

**Controls:** left/right steer, 1 accelerate, 2 brake, PAUSE pauses.
Tap brake while steering at speed to drift. Pass traffic closely for a speed boost.
Steer left or right of the sign at each fork to pick the next course. 7 courses, 8 routes, 2 endings.

**Menus:** button 1 on the title opens the music menu (4 tunes or engine only, with preview); button 2 shows
the Best Tideliners table. Top-eight scores ask for initials and are kept in battery-backed cartridge RAM.
The starter names in the table are made up.

## How it works
- `tools/world.c` builds each course from 3D polygons and renders every camera step.
- `tools/cars.c` models the vehicles and title scene in 3D and renders the sprites.
- `tools/enc.cpp` turns the frames into tile and name-table updates that fit the console's bandwidth.
- `src/video.s` plays that stream; the car's position picks the frame, so driving controls the picture.
- `src/main.c` is the game. `tools/music.py` holds the tunes.

## Build
Needs gcc, g++, python3 + numpy, SDCC 4.2+ and devkitSMS in `~/.devkitsms`.
`sh data.sh` renders and encodes everything, then `sh build.sh` makes `TidelineGT.sms`.
Tests: `smstest TidelineGT.sms tests/route0.txt` (run after a build).

## Not verified
Real hardware, 50 Hz consoles, other emulators, and how the music sounds by ear.
The ROM is 4 MB, so it needs an emulator or flash cartridge that supports that size.
