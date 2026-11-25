# EXP-0022 — Saturn route benchmark and first speed work

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 14 (speed)
- **Evidence** Confirmed, Saturn emulator (Mednafen 1.32.1, muted quiet
  profile, North American BIOS) and Host
- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md)
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question

How far from full speed is the port on the real game, and where does the
time go? The target is one guest frame per Saturn refresh: 3,729 FRT/128
ticks (16.68 ms) for emulation, video conversion and display together.

## Benchmark

`PORT_BENCH=1 ./saturn/port/build.sh` builds `saturn-sor1-bench`. It plays
the [EXP-0004](../EXP-0004/README.md) USA route (1,920 frames) with pad 1
driven from a table, times every frame with the FRT (extended across
VBlanks), and prints a report: per window (frames 1–360 boot and opening,
361–1100 title and menus, 1101–1920 Stage 1) the 68000 emulation ticks per
frame (`STEP`), the video conversion ticks (`CONV`, from the start of the
video sync to just before it waits for the VDPs), the whole video sync
including that wait, and the VBlanks elapsed. It ends with the guest
instruction and cycle counts, an FNV-1a digest of the 68000 RAM, and a
digest of the VDP2 maps and line-scroll tables. `MDRT_PROFILE=1` adds
per-path tick and call counts from `src/mdrt/mdrt_profile.h`;
`VIDEO_FULL_SYNC=1` rebuilds every map each frame as a reference.

Each run used `research/experiments/EXP-0022` working copies of the quiet
profile and a QuickTime capture from which only the final report frame was
kept. Every benchmark finished with **22,456,593 guest instructions,
245,660,658 cycles and RAM digest `B1484E6F`**, the digest of the host
interpreter's RAM after frame 1920. The emulation on the Saturn is the
same as on the host.

## Changes and results

Stage 1 window (820 frames), FRT/128 ticks per frame:

| Build | Emulation | Video incl. wait | Refreshes per frame |
| --- | ---: | ---: | ---: |
| Starting point: static AOT (2,600 instructions), cartridge in High WRAM | 15,501 | 2,950 | 5.26 |
| Cartridge in Low WRAM, profiled AOT (6,000), incremental nametables | 10,929 | 2,309 | 3.77 |
| + 32-bit frame-time arithmetic | 9,591 | 2,612 | 3.48 |
| + inline flags and conditions, size-specialized add/sub/cmp | 9,062 | 2,451 | 3.28 |

1. **Cartridge image in Low WRAM.** `ROM.BIN` now sits on the disc and is
   read into Low WRAM at `0x00280000` at boot with Yaul's `cdfs` and
   `cd_block_sectors_read`, using a 16-entry directory list instead of the
   example's 4,096-entry heap allocation. The cartridge checksum is checked
   before the game starts. High WRAM use fell from `0x060F6060` to
   `0x060781D0` with the same AOT size.
2. **Profile-guided AOT.** Only 18% of all executed instructions, and 67%
   excluding the VBlank wait loop, ran as translated code. Static discovery
   missed code reached through runtime pointers, and execution stayed in
   the interpreter after any instruction the translator could not handle
   until it happened to reach a block entry. `tools/m68k/profile_entries.py`
   derives dynamic entry points from a host instruction trace;
   `aot_recomp.py --profile` seeds them hottest first. Coverage of non-idle
   work rose to 98.3% at 6,000 instructions and 99.9% at 8,000.
   `saturn/port/sor1_aot_profile.txt` (1,419 entries from the route) is
   used by default, and the build now translates 6,000 instructions
   (High WRAM end `0x060CD9C0`). `MOVE to CCR` is now translated.
3. **Incremental nametables.** Any write to a nametable used to rebuild
   the whole 64×64 Saturn map. Only entries in VRAM chunks written since the
   last frame are now converted, for planes A, B and the window. The VDP2
   digest after the route was `828B1255` both ways; forcing full rebuilds
   cost about 7,700 more ticks per Stage 1 frame.
4. **32-bit frame time.** Frame time is now a 64-bit subtraction from a
   per-frame base plus 32-bit arithmetic, removing 64-bit multiplies and
   divisions from every scanline and VDP access.
5. **Translated-code helpers.** N/Z flag updates and condition codes are
   inline (condition codes become compile-time expressions); add, subtract
   and compare are specialized per size with 32-bit carry logic; indexed
   addressing is computed inline.

On the host, all of these kept the interpreter and AOT builds identical to
the EXP-0019 runtime on every frame's registers, cycles and instruction
counts.

## Where the time goes

The profiled build (frames 1–1920, before the idle-loop change below):

| Path | Ticks per frame | Calls per frame |
| --- | ---: | ---: |
| `md_system_step_frame` | 10,097 | 1 |
| `m68k_run` | 9,807 | 260 |
| translated code | 5,138 | 541 |
| idle-loop fast-forward | 2,203 | 462 |
| interpreted instructions | 1,419 | 266 |
| interrupt entry | 4 | 0.9 |

Video conversion takes only 405–625 ticks per frame; the rest of the video
time is waiting for the display. The largest costs are the translated code
itself (about 140–200 SH-2 cycles per 68000 instruction, likely dominated
by instruction-cache misses on 500 KB of generated code) and per-scanline
overhead: 262 run slices per frame, each re-entering dispatch, the idle
fast-forward and the interpreter.

After this profile, the idle fast-forward was changed to start at the
poll's branch as well as its `TST` and to advance whole iterations
between refresh points. On the host this cut interpreted instructions
from 266 to 160 per frame and idle calls from 462 to 356, with identical
results. It has not yet been timed on the Saturn. The remaining
interpreted instructions resume blocks that a scanline boundary split.

The game never enables H-interrupts on the route, and a DMA is in progress
at only 2,046 of the route's scanline starts, so most scanlines need no
event of their own.

The normal image built from these changes booted in Mednafen with the
SEGA logo at about 25 s and the Opening cityscape at about 35 s
(EXP-0019: 50 s). ISO SHA-256
`9642a5604294cd7eaf0b25683ea49072a38b9a15255a5e1531f74ba24ee120c3`.

## Next steps

- Run event-free scanlines as one slice, computing the scanline lazily.
- Make every translated instruction a resumable entry point.
- Reduce per-instruction code: dead-flag elimination, inline WRAM access
  for constant addresses, a combined budget and refresh check.
- Consider the slave SH-2 for video conversion once emulation fits.
