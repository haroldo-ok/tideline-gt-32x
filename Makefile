# Tideline GT 32X.  Needs Chilly Willy's 32XDK (GENDEV), gcc and python3 on the host.
GENDEV ?= /opt/toolchains/sega
SH := $(GENDEV)/sh-elf/bin/sh-elf-
MD := $(GENDEV)/m68k-elf/bin/m68k-elf-
ROM := rom/TidelineGT.32x
CF := -m2 -mb -O2 -fomit-frame-pointer -fwrapv -ffreestanding -fno-asynchronous-unwind-tables -fno-common -DMARS -Wall -Wno-parentheses -Wno-misleading-indentation -Wno-unused-function
OBJ := obj/crt0.o obj/fill.o obj/main.o obj/sound.o obj/render.o obj/game.o obj/course.o obj/font.o obj/drums.o
all: $(ROM)
gen/course.c gen/font.c: tools/bake.cpp tools/scenes.h tools/models.h tools/cars3d.h tools/types.h tools/r3d.h tools/nodes.c tools/world.c tools/course.py tools/skybake.py tools/sky.py tools/bake.sh
	sh tools/bake.sh
gen/drums.c: tools/drums.py
	python3 tools/drums.py
obj/fm.bin: tools/fmmusic.py tools/music.py
	python3 tools/fmmusic.py
obj/mdram.bin: md/main.c md/md.ld
	$(MD)gcc -m68000 -Os -fomit-frame-pointer -ffreestanding -fno-toplevel-reorder -nostdlib -T md/md.ld md/main.c -o obj/mdram.elf
	$(MD)objcopy -O binary obj/mdram.elf $@
obj/md.bin: md/start.s obj/mdram.bin
	$(MD)as -m68000 --register-prefix-optional md/start.s -o obj/mdstart.o
	$(MD)ld -Ttext 0x880800 -e 0x880800 obj/mdstart.o -o obj/md.elf
	$(MD)objcopy -O binary -j .text obj/md.elf $@
obj/crt0.o: mars/crt0.s mars/sega_startup.inc obj/md.bin obj/fm.bin
	$(SH)as --small mars/crt0.s -o $@
obj/fill.o: mars/fill.s
	$(SH)as --small $< -o $@
obj/%.o: mars/%.c mars/mars.h core/*.h gen/course.c
	$(SH)gcc $(CF) -c $< -o $@
obj/render.o: CF := $(CF:-O2=-O3)
obj/%.o: core/%.c core/*.h gen/course.c
	$(SH)gcc $(CF) -c $< -o $@
obj/%.o: gen/%.c core/types.h
	$(SH)gcc $(CF) -O1 -c $< -o $@
$(ROM): $(OBJ) mars/mars.ld
	$(SH)ld -T mars/mars.ld -Map obj/game.map -o obj/game.elf $(OBJ) $$($(SH)gcc -m2 -mb -print-libgcc-file-name)
	$(SH)objcopy -O binary obj/game.elf $@
	python3 tools/fixrom.py $@
	$(SH)size obj/game.elf
	python3 tests/verify_rom.py $@ obj/game.elf --title "TIDELINE GT" --marker "CHOOSE YOUR MUSIC" --marker "AURORA PASS"
