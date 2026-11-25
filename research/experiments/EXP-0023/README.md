# EXP-0023 — Region translation and cheaper scanlines

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 15 (speed)
- **Evidence** Confirmed, Saturn emulator (Mednafen 1.32.1, muted quiet
  profile, North American BIOS) and Host
- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md)
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question

[EXP-0022](../EXP-0022/README.md) left Stage 1 at 9,062 FRT/128 ticks of
68000 emulation per guest frame, 3.28 Saturn refreshes per frame. The
budget for one refresh is 3,729 ticks. How close can the port get without
the 4 MB cartridge, keeping the emulation identical to the host?

## Method

The [EXP-0022 route benchmark](../EXP-0022/README.md#benchmark) was used
unchanged: 1,920 frames of the USA route, the last 820 in Stage 1.
`MDRT_PROFILE=1` builds add per-path timings; their reset now happens at
frame 1100, so the profile covers Stage 1 only. Runs used working copies
of the quiet profile under `research/experiments/EXP-0022/raw/` (not
tracked), and the final report frame was taken from a QuickTime capture.

Every change was first checked on the host. `run_mdrt --cpu-trace` and
`--wram-trace` over the whole route, plus the rendered frames, had to be
byte-identical between the interpreter before the change, the interpreter
after it, and a build with the translated code linked
(`-DMDRT_ENABLE_AOT`). Every Saturn run below ended with **22,456,593
instructions, 245,660,658 cycles, RAM digest `B1484E6F` and VDP2 digest
`828B1255`**, the same as EXP-0022 and the host.

## Changes and results

Stage 1 window (820 frames), FRT/128 ticks per frame. Rows marked *p* are
`MDRT_PROFILE=1` builds.

| Build | Emulation | Refreshes per frame |
| --- | ---: | ---: |
| EXP-0022 end point | 9,062 | 3.28 |
| + scanline merging | 6,643 | 2.63 |
| + system state in High WRAM, VRAM buffer in Low WRAM | 6,005 | 2.50 |
| + combined budget and refresh check | 5,901 | 2.46 |
| + closed-form shifts, direct constant addresses, idle refresh skipping *p* | 5,438 | 2.27 |
| + direct VRAM DMA *p* | 5,183 | 2.02 |
| + region translation with segment checks *p* | 3,977 | 1.69 |
| Same, without profiling | **3,686** | **1.58** |

1. **Scanline merging.** Scanlines with no event of their own now run as
   one 68000 slice. The current line is derived from the time when the
   game reads the HV counter or the VDP status, and line-start work (VBlank
   flags, DMA progress) is applied lazily up to the line being read. Any
   VDP register write that can change interrupts or the display, and any
   DMA start, ends the merged slice (`run_break`). Run slices per frame fell
   from 262 to 7.
2. **Memory placement.** `md_system_t` (CPU, bus and VDP state) is a static
   object in High WRAM, and the 64 KiB VRAM buffer is supplied by the
   caller (`md_system_init` gained a `vram` argument) and placed in Low WRAM
   at `0x00200000`, below the cartridge image.
3. **One check per instruction.** The translated code compared the
   elapsed cycles with the budget and the refresh deadline separately; it
   now compares once with their minimum.
4. **Cheaper translated instructions.** Shifts and rotates use closed
   forms instead of bit loops; reads and writes to constant work RAM or ROM
   addresses are inline; accesses through A7 never take the MMIO path. The
   idle-loop fast-forward skips whole refresh periods in closed form.
5. **Direct VRAM DMA.** 68000-to-VRAM DMA with a word step from ROM or
   work RAM now copies from the source buffers in a tight loop instead of
   one callback per word. A C test compares it with the callback path for
   ROM, the odd ROM end, 128 KiB source wrap, work RAM wrap, the sprite
   table and the cases left to the callback. VDP port writes fell from 995
   to 821 ticks per frame.
6. **Regions.** Stage 1 executed 872 translated blocks per frame averaging
   3.4 instructions, about 650 SH-2 cycles each, so the cost was the block
   entry and exit, not the instructions. Blocks are now grouped into regions
   of up to 400 instructions along branch, call and return edges; each
   region is one C function. A branch to a block in the same region is a
   `goto`, and returns and jumps through registers or tables reach in-region
   blocks through a local `switch`. Region calls fell to 114 per frame.
7. **Segment checks.** In a large function every per-instruction budget
   exit became an SH-2 far jump through a literal pool, and the first region
   build was 250 KB larger and overflowed High WRAM. Instructions are now
   grouped into segments that end after any instruction that reads the time
   (may reach MMIO), takes a variable number of cycles, or lets a refresh
   pass inside itself (MOVEM). Since no instruction before a segment's last
   observes the time, the refresh delays due at its instruction starts are
   charged once at the segment entry (`aot_refresh_block`). A segment that
   might reach the budget exits to the interpreter, which runs exactly to
   the next block entry. The break test after MMIO instructions became one
   bitwise expression. The image ends at `0x060E5680`, below the
   `0x060F0000` of the block-per-function build.

A size-optimized build of the translated code (`AOT_OPT=Os`) was 12% slower
(4,969 against 4,427 translated-code ticks per frame), so instruction-cache
misses on code size are not the main cost; `-O2` stays the default.

Without profiling, Stage 1 68000 emulation now takes 3,686 ticks per
frame, inside the 3,729-tick refresh budget on its own. Video conversion
adds about 550 ticks, and with the wait for the display a guest frame
takes 1.58 refreshes on average; 343 of the 820 Stage 1 frames exceeded the
budget. Boot and opening take 4,902 ticks per frame and the title and menus
3,401.

## Tests

- `tests/c/test_md_vdp.c` compares direct and callback DMA.
- `tests/unit/test_aot_recomp.py::test_aot_regions_and_segments_match_interpreter`
  runs a program with long pure runs, MMIO-style accesses, a variable
  shift, MOVEM and an overlapping block entry under 128 refresh phases and
  8 slice sizes, comparing registers, cycles, instruction counts, refresh
  deadline and work RAM with the interpreter. It fails if MOVEM is allowed
  inside a segment or if the block refresh charge is dropped.
- `tests/c/test_m68k.c` covers the closed-form shifts exhaustively and the
  idle refresh skipping over 4 refresh phases.

## Where the time goes now

The profiled Stage 1 frame (3,977 ticks): translated code 2,987 (100
calls), interpreted instructions 423, idle fast-forward 203, VDP port writes
735 within those. Video conversion stays at about 550 ticks per frame.

## Images

The normal image (ISO SHA-256
`54b31c8e4e21d7b9b536d35871a4393699a707fcc6aebe688201fe9aa8a09d55`, High
WRAM end `0x060E58B0`) booted in muted Mednafen to the license screen and
showed the Opening city scene with its scrolling text by 30 s of emulated
time (EXP-0022: about 35 s). The non-profiled benchmark ISO SHA-256 was
`5fa2fe75041bbc6ceb020cef6021cf4c2d20dc4537a228eafddc61f100ad526d`.

## Next steps

- Keep 68000 registers in locals across a region where no helper can see
  them, and drop flag updates that a later instruction overwrites.
- Tune the region size; translate more instructions now that the image
  has room.
- Move video conversion to the slave SH-2.
