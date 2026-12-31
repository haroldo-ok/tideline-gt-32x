# Tideline GT 32X

A real-time 3D port of Tideline GT (Sega Master System) to the Sega 32X. `rom/TidelineGT.32x` is the 2 MB cartridge image.

Brings together the Master System game (28 December 2026) and the Genesis streamed edition. Everything is still drawn live:
no pre-rendered pictures are used for roads, scenery, cars, the route map or the endings. Only the skylines are bitmaps.

**Controls:** left/right steer, B or C (or up) accelerate, A or down brake, Start pauses (A then quits).
Tap brake while steering at speed to drift. Steer left or right of the sign at each fork.

- **Grand Tour** - four courses, three forks, easy / normal / hard. **Rival Duel** - the same roads against Marlow.
  **Time Attack** - any of the eight courses alone, best times saved.
- **Cars** - Tern (balanced), Skua (fast, heavy), Plover (quick, grips).
- Close calls and long drifts within four seconds of each other build a chain, up to X9, that multiplies their points.
- Records from the earlier 32X version still load; the new times are stored beside them.

## What uses which chip
- **Master SH-2** - rules, menus, 3D transform, polygon list for the next frame, then half the fill and the HUD.
- **Slave SH-2** - fills the other half of the picture (bands from the top while the master works up from the bottom),
  draws the HUD when the master is still busy, and mixes stereo sound in the DMA-end interrupt: engine, skid, crash, rough road, boost, traffic passing left or right,
  and the music's drum kit (`tools/drums.py`), triggered by the 68000 through COMM4/COMM6.
- **32X VDP** - 320x224, 256 colours, double buffered; the overwrite window does the see-through menu panels.
- **68000** - runs from work RAM: pad, battery-backed records, and the music: the Genesis version's arrangement (solos, key change,
  drum grooves) with a sixth FM voice added (`tools/fmmusic.py`).

Rules run 30 times a second on 60 and 50 Hz consoles alike.

## How the scenery stays real time
`tools/bake.cpp` runs the Genesis version's model code, but keeps the polygons instead of drawing them. For each model it works out,
from 16 directions and 3 distances, which faces show and the order to paint them in, so the console needs no depth buffer and no sorting.
It also places every object (`tools/objects.py`, `tools/course.py`), and picks each course's 256 colours. `tools/skybake.py` makes the skylines.
`xface` in `mars/fill.s` transforms the corners.

A governor shortens the draw distance (`detail` 0..3) if frames take longer than two vertical blanks.

## Build and test
    make                                  # needs Chilly Willy's 32XDK 20220418 in /opt/toolchains/sega
    sh host/all.sh                        # the same game core on the desktop, with sanitizers
    gcc -O2 -w -o obj/harness tests/harness.c -ldl
    obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/play.txt shots
    obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/modes.txt shots      # duel, pause and quit, time attack, saved time
    obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/attract.txt shots
    REGION=Europe obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/pal.txt shots
    python3 tests/tunes.py                # checks every tune's loop point

    sh tests/solo.sh 0 && python3 tests/balance.py 0    # record each music part on its own and compare levels

`tests/profile.sh` and the "cache/bus estimate" need a PicoDrive build with extra counters (tests/picodrive-profile.patch).

Results in PicoDrive: about 30 pictures a second on average on a full tour, with the view distance shortened at times;
nearer 23 with an estimate of cache and bus delays added.

## Not verified
This build on real hardware. An earlier build was reported to play and sound right on an original console; this one is new code
in the renderer, sound and saves. Nobody has judged the new music by ear: levels and notes were measured.

Start-up code and register map adapted from haroldo-ok/hexgl-32x (MIT, see mars/LICENSE-startup.txt).
