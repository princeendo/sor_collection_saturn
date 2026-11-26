# EXP-0025 — Per-frame cost attribution, inline work RAM access, cheaper video and frame pacing

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 17 (speed)
- **Evidence** Confirmed, Saturn emulator (Mednafen 1.32.1, muted quiet
  profile, North American BIOS) and Host
- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md)
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question

[EXP-0024](../EXP-0024/README.md) left Stage 1 at 1.37 Saturn refreshes per
guest frame, with averages just inside the budget. Averages hide which
frames miss a refresh and why. Where does each frame's time go, and what
brings the frames that miss back inside one refresh?

## Method

### Per-frame dump

`BENCH_DUMP=1 PORT_BENCH=1 ./saturn/port/build.sh` adds a per-frame record
to the [route benchmark](../EXP-0022/README.md#benchmark): the 68000 step,
the video conversion and the whole frame in FRT/128 ticks, and with
`MDRT_PROFILE=1` the `RUN`, `AOT`, `IDLE`, `STEP` and `VDPW` profile slots.
After the route the records, the final instruction and cycle counts and the
two report digests are written over the internal backup RAM, which Mednafen
saves as a raw 32 KiB `.bkr` file on exit.
[`tools/saturn/run_bench.sh`](../../../tools/saturn/run_bench.sh) runs one
image unattended and
[`tools/saturn/bench_dump.py`](../../../tools/saturn/bench_dump.py) reads the
file: `summary` prints the distribution per route window and whether the
totals match the reference route, `fit` joins the records with host event
counts.

### Host event counts

The emulation is identical on the host and the Saturn, so guest frame N is
the same work on both. `run_mdrt --frame-stats FILE` (a `-DMDRT_PROFILE`
build) writes, per frame, the instructions run as translated code, covered
by the idle fast-forward and interpreted, the `m68k_run` slices, the VDP
data and control port writes, the data writes that take a FIFO slot in
active display, and the DMA bytes. A least-squares fit of Saturn ticks on
these counts gives a cost per event; single frames with known contents
check it.

### Parity gate

[`tools/mdrt/route_parity.sh`](../../../tools/mdrt/route_parity.sh) builds
the interpreter and the translated-code runner from the working tree, plays
the 1,920-frame route and prints SHA-256 digests of the per-frame CPU trace
(registers, cycles, instructions), the per-frame work RAM trace and the 17
checkpoint PPMs, plus `run_mdrt`'s summary line, which now ends with an
FNV-1a digest of the final VRAM, CRAM, VSRAM and sprite table cache. A
reference file was produced from the previous commit's runtime and
translator (`21c0cb6`, with this experiment's `run_mdrt.c`); every change
below reproduced it exactly, for the interpreter and for translated code,
before any Saturn run:

```text
cpu  530851a993376dbc62e7f6ad285a8c0f5e9d249ba8c35a77ef67d8d9d058e49d
wram 6e4dcce3afca5f2b46efc16b3a074b98e8f45040da9c35000d5e836188da88a3
ppm  95732578e552dfcfd665dbcf9cc7695c98ca2131047225cb657f2826ddb4492e
vdp  373BEA16 (22,456,593 instructions, 245,660,658 cycles)
```

Runs used working copies of the quiet profile under
`research/experiments/EXP-0025/raw/` (not tracked).

## Findings

### 1. One refresh is 3,507 ticks, not 3,729

The dump's whole-frame time is 3,506 or 3,507 ticks for every frame shown
on time, and 7,014 to 7,016 for a frame that takes two. The display runs
in the 320-pixel mode, where the system clock is 26.8 MHz; 3,729 is the
figure for the 352-pixel mode's 28.6 MHz clock. EXP-0022 to EXP-0024 judged
frames against a budget 6% too large. `BUDGET_TICKS` is now 3,507, and the
"refreshes per frame" columns of those experiments, which count VBlanks,
are unaffected.

### 2. The Stage 1 window is four different workloads

Host counts of non-idle instructions per frame split the 820-frame window:

| Frames | What | Instructions per frame |
| --- | --- | ---: |
| 1101–1303 | menus and transition | 600–2,600 |
| 1304–1357 | stage load (decompression) | 13,587 |
| 1358–1692 | round start | 700–1,800 |
| 1693–1808 | busy (every frame) | 6,939 |
| 1809–1920 | walking, player only | 2,226 |

The game waits for VBlank twice per logic step, so it updates sprites and
the status bar on alternate frames. The window average hid that the light
gameplay frames sat exactly at the limit (3,539 ticks of work on the frames
with a VBlank update) and that the busy frames never fit.

### 3. Where a frame's time went (baseline)

For frame 1425 (691 translated instructions, 124 data port writes, 18
control port writes, a 640-byte DMA) the profiled baseline spent 1,845
ticks in the step: 691 in VDP port writes, about 800 in the other
translated code, 200 outside `m68k_run` and about 115 in idle
fast-forward attempts and interpreted instructions. A frame of translated
code alone cost 0.6 to 1.0 ticks (75 to 130 SH-2 cycles) per 68000
instruction.

- **Scanline bookkeeping: 190 ticks per frame.** A merged slice applied
  its line events one line at a time (224 calls with a 64-bit multiply and
  a modulo each).
- **VDP data port writes: 3.5 ticks (450 SH-2 cycles) each.** The game
  rewrites the 120-word status bar through the data port in every VBlank
  update. All 124 writes are in VBlank and take the short FIFO path; the
  cost is the length of the path (helper, bus callback, range checks, VDP
  write, dirty marking, break check).
- **Memory helpers.** Executed per light gameplay frame (2,223
  instructions): 1,016 out-of-line memory helper calls and 670
  `aot_io_break` tests (0.46 and 0.30 per instruction), against 548 inline
  flag updates and about 150 arithmetic helper calls.
- **Interpreted instructions cost about 1,000 SH-2 cycles each**, counting
  the failed translated-code lookup and idle probe before each one. They
  come from slice ends: a run of instructions that might cross the end of
  a slice is left to the interpreter, and a frame had 5 to 9 slices.
- **Video conversion: 620–690 ticks on update frames, 200 otherwise.**
  Every status bar word and the whole sprite table were converted again
  each update although their contents had not changed, each plane entry
  took two software divisions, and dirty ranges were tested bit by bit
  through a library shift.

## Changes and results

Lockstep benchmark (the display is waited for after every frame), FRT/128
ticks per frame. "Light" is frames 1809–1920, "busy" 1693–1808, "load"
1304–1357.

| Build | Stage 1 step | conv | refreshes/frame | Light step | Light on time | Busy step | Busy on time | Load step |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| EXP-0024 final (`base`) | 3,034 | 552 | 1.373 | 2,516 | 92/112 | 4,347 | 6/116 | 11,171 |
| A: runtime paths | 2,609 | 548 | 1.317 | 2,182 | 110/112 | 3,922 | 7/116 | 10,297 |
| B: + inline work RAM access | 2,309 | 548 | 1.251 | 1,833 | 111/112 | 3,369 | 41/116 | 8,909 |
| D: + video, shifts, idle probe, slices | 2,318 | 69 | 1.217 | 1,781 | 111/112 | 3,314 | 63/116 | 9,152 |
| F: + quick data port writes, inline constant shifts | **2,115** | **69** | **1.171** | 1,670 | 111/112 | 3,095 | 88/116 | 8,080 |

Title and menus went from 1.329 to 1.139 refreshes per frame (695 of 740
frames on time, from 578), boot and opening from 1.958 to 1.768. In build
F 738 of the 820 Stage 1 frames take one refresh (611 before); 49 of the
other 82 are the stage load.

**A. Runtime paths** (`src/mdrt/md_bus.c`, `md_vdp.c`).

1. Line events of a merged slice in closed form when no DMA is in
   progress: the end of VBlank at line 261 and the H-Int counter, which
   steps once per active line and repeats every `reg[10] + 1` lines.
2. Frame-relative times as 32-bit values (`line_mclk0`, `dma_end_mclk`,
   `fifo_mclk`, `ym_busy_mclk`, the DMA arithmetic). They stay below
   2^21; the 64-bit versions called `__divdi3`.
3. VDP ports tested before the other MMIO ranges; outside active display a
   data write only advances the FIFO index, without a call.
4. 68000-to-VRAM DMA moves runs of words that wrap in neither the source
   window, the source memory nor VRAM, with dirty units and the sprite
   table cache updated per run.
5. Bit masks from a table: the SH-2 has no variable shift, so `1u << n` is
   a library call.

**B. Inline work RAM access** (`tools/m68k/aot_recomp.py`,
`src/mdrt/m68k_aot.h`).

1. A memory access tests its address inline (`AOT_WRAM_OK8/16/32`: bits
   23..21 set, even, a long not wrapping) and reads or writes work RAM
   directly. Other addresses (ROM, odd, MMIO) take an out-of-line helper.
2. A helper access that must end the block (an interrupt request, a DMA
   halt between cycles, a slice break) sets `cpu->aot_brk`; the stub clears
   the block's `budget` and `lim`, so the next segment check leaves with
   the next instruction as exit PC. The `aot_io_break` test after every
   MMIO-capable instruction is gone.
3. Segment checks and slow paths are emitted after their block. Locals
   have function scope so a stub may jump back into the instruction.
4. A word or byte result is stored to the low part of a data register
   (`AOT_DW`, `AOT_DB`) instead of load, mask, merge and store.

**D. Video, shifts, idle probe and slices.**

1. `dirty_tiles` and `sat_dirty` are set only when VRAM bytes or a sprite
   table cache entry change (`md_vdp.c`); `cram_dirty` only when a color
   changes. The sprite command list is rebuilt only when the cache, its
   base or the display width changed (`saturn_video.c`).
2. Plane entries are split with fixed shifts, dirty ranges tested a word at
   a time with table masks.
3. Logical shifts multiply by a power of two from a table; the product
   holds the result and the last bit shifted out (`aot_shift_fast`).
   `tests/c/test_aot_shift.c` compares all twelve closed-form helpers with
   the bit-by-bit reference for every byte and word value and every count.
4. The idle fast-forward rejects other code with one opcode read.
5. The rest of line 224 after the VInt point merges with the VBlank lines
   after it, and with H-Int off and no DMA a slice runs to the end of the
   frame; code that reads the VBlank flag applies the line 261 event first
   (`md_vblank_end_sync`). Slices per frame fell from 9.0 to 6.0 over the
   route and interpreted instructions from 24.3 to 16.7; a frame without a
   VBlank update has 2 slices and 5 interpreted instructions (from 5 and
   26), worth 175 ticks.

Frames with a VBlank update were 50 to 90 ticks slower in D than in B
(1,219 to 1,308 for frame 1425) while the others were 175 faster: the
changed-contents tests on data writes and DMA, and the VBlank flag check,
lengthen the VDP paths they were added to. The conversion they avoid is
480 ticks on the same frames. F takes that back.

**F. Quick data port writes and inline constant shifts.**

1. `m68k_bus_t.quick_write16` is an optional short path for a 16-bit MMIO
   write from translated code. The Mega Drive bus supplies one for a VRAM
   word through the data port while no FIFO slot timing applies (VBlank,
   checked against a precomputed end-of-VBlank cycle, or display off). It
   skips publishing the time, the general port decoding and the break
   test. 72% of the route's VDP port writes take it (67 of 92 per frame).
   Frame 1425 went from 1,308 to 1,091 ticks.
2. A shift with an immediate count calls the always-inline closed form,
   which folds to a fixed shift, instead of the out-of-line helper. The
   stage load went from 9,152 to 8,080 ticks per frame.

The Saturn runs of builds D and F and of both pacing runs ended with
22,456,593 instructions, 245,660,658 cycles, WRAM digest `B1484E6F` and
VDP2 MAPS digest `828B1255`, read from the dump header, and with no
difference between the guest VRAM and the three Saturn tile stores. The
earlier dumps (`base`, A, B) carry no totals. Build F's image ends at
`0x060E7EA0` of High WRAM (EXP-0024: `0x060E31B0`; limit `0x060F8000`);
ISO SHA-256
`cf1bb36b721416a50b01ce7f17ded7030ebdd42373f6d91501bccfdaa6e4bb44`,
Satiator BIN SHA-256
`ad9ca44e8f19c3646594fff1d5461442e72a90fb73e051f2d9ae03f72f8b721b`.

## Frame pacing

Waiting for the display after every frame turns any overrun into a whole
lost refresh: build F's busy frames average 3,095 + 76 ticks of work, 90%
of a refresh, yet take 1.24 refreshes each because the frames with a
VBlank update run 3,300 to 3,500 ticks and miss.

`saturn/port/main.c` now paces frames (`pace_present`). A guest frame is
due at the VBlank after the one it started at.

- Ready in time: it is handed to the VDPs and the display is waited for,
  as before.
- Late, or predicted to be late once converted (time since VBlank + the
  last conversion time + 150 ticks of slack): it is handed over without
  waiting, shows at the next VBlank, and the next frame starts at once.
- Late while the VDPs still hold the previous hand-over: it is dropped.
- In time while the VDPs still hold a late frame: the display is waited
  for and this frame is dropped, so the display does not stay one frame
  behind the emulation.

At most one refresh of catching up is allowed, so a long stall (a stage
load) is not followed by a burst faster than real time. `PACING=0` builds
without it. The first version skipped up to two late frames and then
waited for the display; that wait cost a refresh every few frames under
sustained load (busy section 89.1%).

`BENCH_PACED=1` plays the route this way. Speed is guest frames per Saturn
refresh; "shown" counts frames handed to the VDPs.

| Section (frames) | EXP-0024, lockstep | F, lockstep | F, paced | Shown |
| --- | ---: | ---: | ---: | ---: |
| Boot and opening (1–360) | 51.1% | 56.6% | 64.2% | 355/360 |
| Title and menus (361–1100) | 75.3% | 87.8% | 92.0% | 730/740 |
| Stage 1 window (1101–1920) | 72.8% | 85.4% | 91.8% | 792/820 |
| — menus and transition (1101–1303) | 90.2% | 99.0% | 99.5% | 202/203 |
| — stage load (1304–1357) | 27.2% | 33.9% | 42.9% | 54/54 |
| — round start (1358–1692) | 97.7% | 98.8% | 100.0% | 331/335 |
| — busy (1693–1808) | 51.1% | 80.6% | 99.9% | 95/116 |
| — light gameplay (1809–1920) | 84.9% | 99.1% | 100.1% | 110/112 |

The two gameplay sections of the route run at full speed. What is left of
the Stage 1 window's shortfall is the stage load: 54 frames of
decompression at 13,587 instructions each, which keep the 68000 busy for
the whole frame on the Mega Drive too and cost 8,080 ticks (2.3
refreshes) here.

## Video check

The sprite command list and the tile stores are not part of the VDP2 MAPS
digest, so the changed-contents tracking and the cached sprite list needed
their own check. `BENCH_VERIFY=1` folds every frame's video output (the
VDP1 command list handed over, the four maps, both line-scroll tables and
the 64 colors) into a running digest, and the report compares the guest
VRAM with the three Saturn tile stores word by word.

| Build | Per-frame video digest | Tile store mismatches |
| --- | --- | ---: |
| `BENCH_VERIFY=1` | `283C8AA5` | 0 |
| `BENCH_VERIFY=1 VIDEO_FULL_SYNC=1` (maps and sprite list rebuilt every frame) | `283C8AA5` | 0 |

Both ended with the reference totals. On this route the incremental
conversion produces, on every frame, what a full rebuild produces.

The playable `saturn-sor1` image built from the same tree (ISO SHA-256
`aa424879e36ed6bf5819254b3aca8a6f8641348f49d09b0c64121115233b3798`, Satiator BIN SHA-256
`8e407cbfd7e75933e4a88ec820fe6ed8996f44439e5b38efcfeaa556c10d29a4`, High
WRAM end `0x060E5190`) booted in muted Mednafen with pacing on: SEGA logo
at 20 s of capture, Opening cityscape at 26 s, scrolling narration at 32,
38 and 44 s, all clean.

## What did not work

- **Out-of-line stubs stay in line.** With `no-reorder-blocks` GCC 11.2
  still places each stub right after its test (the block order in the
  `optimized` dump already has it there from the `pre` pass on;
  `-fno-tree-pre`, `-fno-code-hoisting` and `-fno-tree-tail-merge` did not
  change it), so the hot path is a taken branch over 20 to 30 bytes.
  Default block reordering moves them away but grew the translated code
  from 690,442 to 761,402 bytes, which would leave about 1 KiB below the
  High WRAM limit.
- **Two Mednafen instances at once**, or one whose window is covered, stay
  near 2% CPU on macOS and never finish. `run_bench.sh` now passes
  `-video.glvsync 0 -video.blit_timesync 0`.

## Reproduce

```sh
# Host gate (prints PARITY OK; compare with a saved digests.txt).
tools/mdrt/route_parity.sh local/mdrt/exp25/parity

# Host event counts per frame.
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_ENABLE_AOT -DMDRT_PROFILE \
  -Isrc/mdrt tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c \
  src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  local/mdrt/exp25/parity/aot_gen.c -o local/mdrt/exp25/run_aot_prof
./local/mdrt/exp25/run_aot_prof --frame-stats local/mdrt/exp25/frames.csv \
  ntsc-u local/inputs/streets-of-rage-world.gen local/mdrt/exp25/run1 \
  360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- \
  60:R 60:- 90:R 60:-

# Saturn timing run and its reading.
PORT_BENCH=1 BENCH_DUMP=1 ./saturn/port/build.sh
run=$(tools/saturn/run_bench.sh "$build_dir" \
  research/experiments/EXP-0025/raw stepD 100)
./invenv.sh python -m tools.saturn.bench_dump summary "$run"/sav/*.bkr
./invenv.sh python -m tools.saturn.bench_dump fit "$run"/sav/*.bkr \
  local/mdrt/exp25/frames.csv --first 1101
```

`build_dir` is the directory `build.sh` prints. Add `BENCH_PACED=1` for the
pacing run, `BENCH_VERIFY=1` (with and without `VIDEO_FULL_SYNC=1`) for the
per-frame video check and `MDRT_PROFILE=1` for the profile slots.

## Tests

- `tests/c/test_aot_shift.c`: closed-form shift helpers against the
  bit-by-bit reference (every byte and word value, every count, both X
  states; sampled and edge longs).
- `tests/c/test_md_vdp.c`: `md_vdp_data_write_vram` against
  `md_vdp_data_write16` for tiles, the sprite table, an address wrap, an
  odd step, an odd address, CRAM, VSRAM and a pending fill; four more DMA
  cases (across the sprite table start, both wraps in one run, length 0,
  single words at the table's end).
- `tests/unit/test_bench_dump.py`: the three dump formats, the route
  totals check and the least-squares fit, on synthetic data.
- `./invenv.sh pytest -q`: 94 passed.

## Limits

- Timings are Mednafen's. A physical Saturn has not run these images; its
  cache-miss and bus costs decide how the gains carry over.
- The route's gameplay is light: one player, no enemies on screen. The
  busy section is the heaviest steady load measured (6,939 instructions
  per frame) and sits at 90% of a refresh.
- The video check covers this route. Other games and later stages use VDP
  features the route does not (H-Int raster effects, window plane
  changes, shadow/highlight).
- Pacing shows a late frame one refresh late and drops a frame when two
  finish within one refresh; nothing here measures how that looks or
  feels in play.

## Next steps

- Stage load and other full frames: translated code still costs about 76
  SH-2 cycles per 68000 instruction there (8,080 ticks for 13,587
  instructions). Flags are the largest remaining share: every `MOVE`,
  `TST` and logic instruction updates `cpu->sr` in memory (about 11 SH-2
  instructions), and `ADD`/`SUB`/`CMP` call a helper. Keeping N and Z as
  the last result in locals, with C, V and X in a register and `cpu->sr`
  written only at exits, would cut most of it; exits need the exact SR
  because an interrupt pushes it into work RAM.
- Out-of-line stubs: keep `rdl` and `budget` in the CPU state instead of
  locals so a stub is one call, and measure the image size against
  default block reordering again.
- VRAM fill and copy still run a byte at a time (frame 1: 32,523 ticks for
  one 64 KiB fill).
- Check pacing in play and on hardware, then wire SCSP audio with FM and
  PSG synthesis on the slave SH-2, which this work leaves free.
