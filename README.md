# Tideline GT 32X

A real-time 3D port of Tideline GT (Sega Master System) to the Sega 32X. `rom/TidelineGT.32x` is the 2 MB cartridge image.

Based on the 23 December 2026 Master System source: longer courses, 50 s start timer, 36-37 s checkpoints, sectioned tunes
that loop past their intro. Older saved records are replaced, because times on the longer courses do not compare.

**Controls:** left/right steer, B or C (or up) accelerate, A or down brake, Start pauses.
Tap brake while steering at speed to drift. Steer left or right of the sign at each fork.

## What uses which chip
- **Master SH-2** - rules, menus, 3D transform, polygon list for the next frame, then half the fill and the HUD.
- **Slave SH-2** - fills the other half of the picture (bands from the top while the master works up from the bottom),
  and mixes stereo sound in the DMA-end interrupt: engine, skid, crash, rough road, boost, traffic passing left or right,
  and the music's drum kit (`tools/drums.py`), triggered by the 68000 through COMM4/COMM6.
- **32X VDP** - 320x224, 256 colours, double buffered; the overwrite window does the see-through menu panels.
- **68000** - runs from work RAM: pad, FM + PSG arrangement of the original tunes (`tools/fmmusic.py`; part levels in `MIX` and `DRUMVOL`), battery-backed records.

A governor shortens the draw distance (`detail` 0..3) if frames take longer than two vertical blanks.

## Build and test
    make                                  # needs Chilly Willy's 32XDK 20220418 in /opt/toolchains/sega
    sh host/all.sh                        # the same game core on the desktop, with sanitizers
    gcc -O2 -w -o obj/harness tests/harness.c -ldl
    obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/play.txt shots
    obj/harness picodrive_libretro.so rom/TidelineGT.32x tests/attract.txt shots
    python3 tests/tunes.py                # checks every tune's loop point

    sh tests/solo.sh 0 && python3 tests/balance.py 0    # record each music part on its own and compare levels

`tests/profile.sh` and the "cache/bus estimate" need a PicoDrive build with extra counters (tests/picodrive-profile.patch).

## Not verified
Real hardware. PicoDrive does not model the SH-2 cache, so timing there is optimistic. Not tuned for 50 Hz consoles
(the game runs about a sixth slower). Nobody has judged the music and sound balance by ear.

Start-up code and register map adapted from haroldo-ok/hexgl-32x (MIT, see mars/LICENSE-startup.txt).
