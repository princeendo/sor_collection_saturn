# EXP-0024 — Profiled fallthrough blocks, single-call read helpers and dead-flag elimination

- **Date** 2026-11-25
- **Task** PORT-001, checkpoint 16 (speed)
- **Evidence** Confirmed, Saturn emulator (Mednafen 1.32.1, muted quiet
  profile, North American BIOS) and Host
- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13
- **SDK** [Pinned Yaul 1.0.0](../EXP-0002/README.md)
- **Input** World cartridge, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`, unchanged

## Question

[EXP-0023](../EXP-0023/README.md) left Stage 1 at 3,686 FRT/128 ticks of
68000 emulation per guest frame, and 1.58 Saturn refreshes per frame
including video conversion (budget: 3,729 ticks total). How much further can
translated-code coverage, memory-helper overhead and within-segment dead-flag
elimination bring Stage 1 without the 4 MB cartridge, while keeping the
emulation identical to the host?

## Method

The [EXP-0022 route benchmark](../EXP-0022/README.md#benchmark) was used
unchanged: 1,920 frames of the USA route, the last 820 in Stage 1. Runs used
working copies of the quiet profile under `research/experiments/EXP-0024/raw/`
(not tracked), with QuickTime `cscd` captures from which only the report or
boot frames were kept.

Every change was first verified on the host against the interpreter using
`./invenv.sh pytest -q` and full 1,920-frame `run_mdrt --cpu-trace` and
`--wram-trace` runs plus rendered PPMs. Every Saturn run below ended with
**22,456,593 instructions, 245,660,658 cycles, WRAM digest `B1484E6F` and
VDP2 MAPS digest `828B1255`**, identical to EXP-0022, EXP-0023 and the host.

## Changes and results

Stage 1 window (820 frames), FRT/128 ticks per frame. Rows marked *p* are
`MDRT_PROFILE=1` builds.

| Build | Emulation | Over budget | Refreshes per frame | High WRAM end |
| --- | ---: | ---: | ---: | --- |
| EXP-0023 profiled baseline *p* | 3,977 | — | 1.69 | `0x060E58B0` |
| EXP-0023 non-profiled baseline | 3,686 | 343 | 1.58 | `0x060E5680` |
| + fallthrough-aware profile (`1,998` entries) *p* | 3,432 | 276 | 1.50 | `0x060E5800` |
| + single-call `aot_r*x` (WRAM first), `aot_be_*32`, local `aot_wram`/`aot_rom` *p* | 3,307 | 246 | 1.45 | `0x060E6800` |
| + within-segment dead-flag elimination *p* | 3,196 | 237 | 1.42 | `0x060E31F0` |
| + region packing + jump-table edges (reverted) *p* | 3,271 | 257 | 1.45 | `0x060E01F0` |
| Final non-profiled build (first three changes) | **3,031** | **208** | **1.37** | `0x060E31B0` |

1. **Fallthrough-aware entry profiling.** `tools/m68k/profile_entries.py`
   previously checked only `pc == prev + length`, treating fallthrough after
   a non-taken `Bcc` or `DBcc` as sequential even though `build_blocks` ends
   blocks on `not decoded.fallthrough`. Those hot fallthroughs were pushed to
   the end of the discovery queue and truncated at `max_insns=6000`. Checking
   `info[1]` (`decoded.fallthrough`) raised `saturn/port/sor1_aot_profile.txt`
   from 1,419 to 1,998 entry points (all 1,998 covered within 6,000
   instructions). Stage 1 AOT dispatches fell from 100 to 30 per frame,
   interpreted `STEP` from 423 to 144 ticks/frame, and `IDLE` from 203 to
   76 ticks/frame.
2. **Streamlined memory helpers.** `aot_r8x`/`aot_r16x`/`aot_r32x` in
   `src/mdrt/m68k_aot.h` previously checked ROM/WRAM and then called the
   non-inlined `aot_r8`/`aot_r16`/`aot_r32` (two nested calls and duplicate
   checks). Host measurement showed Stage 1 `aot_r*x` reads hit WRAM 73.5%
   (`309,116`), ROM 18.9% (`79,259`), and MMIO 7.6% (`31,999`). Factoring
   `aot_r{8,16,32}_fast` to check WRAM first, adding aligned `aot_be_r32`/
   `aot_be_w32`, and caching `aot_wram`/`aot_rom` locally inside each region
   function saved 125 ticks/frame.
3. **Within-segment dead-flag elimination.** Inside a multi-instruction check
   segment (`_segments`), the budget check runs once at entry and no
   instruction before the last can exit or expose `cpu->sr`. Backward CCR
   liveness (`_ccr_rw`) starting from `FLAG_ALL` at segment end drops
   overwritten `aot_nz_*` calls, bit-op `Z` updates, and `aot_add_*`/
   `aot_sub_*`/shift helpers (inlining plain masked arithmetic/shifts) while
   preserving `X` whenever a later `ADDX`/`SUBX`/`NEGX`/`ROXL`/`ROXR` reads
   it. Emulation dropped 111 ticks/frame and `.text` shrank by 13.8 KiB.
4. **Region packing (reverted).** Packing the 349 BFS regions first-fit into
   15 functions of 400 instructions and adding jump-table edges to
   `_block_successors` saved 12 KiB of code size (`0x060E01F0`) but slowed
   Stage 1 by 75 ticks/frame (`3,271` vs `3,196`) without reducing the 30
   AOT calls/frame, because bundling cold/unrelated blocks into hot C
   functions hurt register allocation and instruction-cache locality. It was
   dropped.

## Final non-profiled benchmark and Stage 1 breakdown

Non-profiled `PORT_BENCH=1` results across all three route windows (FRT/128
ticks per frame; budget 3,729):

| Window | Frames | STEP/F | MAX | CONV/F | VIDEO/F | OVER | VB | Refreshes/F |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Boot and opening | 360 | 4,903 | 60,704 | 384 | 1,969 | 116 | 705 | 1.96 |
| Title and menus | 740 | 2,617 | 63,761 | 589 | 2,055 | 162 | 986 | 1.33 |
| Stage 1 | 820 | 3,031 | 62,278 | 547 | 1,784 | 208 | 1,126 | 1.37 |

On Stage 1, 68000 emulation (`3,031`) plus video conversion (`547`) averages
**3,578 ticks/frame**, inside the 3,729-tick refresh budget, with 612 of
820 frames (74.6%) completing within one refresh.

Profiled Stage 1 breakdown (`3,196` ticks/frame in `step3.ukktjawl`):
- `FRAME` `3,195` (`1`/f), `RUN` `2,992` (`7`/f), `AOT` `2,711` (`30`/f)
- `IDLE` `76` (`23`/f), `STEP` `147` (`20`/f), `IRQ` `3` (`0`/f), `VDPW` `734` (`136`/f)

## Tests

- `tests/unit/test_profile_entries.py::test_not_taken_branch_fallthrough_becomes_entry`
  verifies non-taken branch fallthroughs create their own entry points.
- `tests/unit/test_aot_recomp.py::test_aot_dead_flags_within_segment_and_x_live`
  verifies dead CCR updates are eliminated within a segment, `X` is preserved
  when read by `ROXL.W`, and CPU/WRAM state matches the interpreter across all
  128 refresh phases and 8 slice sizes.
- Host `./invenv.sh pytest -q` (88 tests) and full 1,920-frame `--cpu-trace`,
  `--wram-trace`, and PPM parity passed.

## Images

- Final non-profiled benchmark ISO SHA-256:
  `4a545e0f6f7466fd299e37c808238ec2150ba3207553af524739e9a456b024c2`
  (High WRAM end `0x060E31B0`, Satiator BIN SHA-256
  `b1349b0dd873c85a97e2266e1b6ad5155e7405563c2c1956c6b7aab126918c62`).
- Playable `saturn-sor1` ISO SHA-256:
  `0d791b42c8f5a6567ab99ec9a918772b29eedc2e9b8d88283cc7d50b9f120005`
  (High WRAM end `0x060E2700`, Satiator BIN SHA-256
  `f8d796f2c69634714a2fbd99f2fe9084b8d5563724c8b72e59e55eff1e9c52be`).
  Booted in muted Mednafen through the SEGA license screen (`t=10 s`),
  Opening cityscape (`t=28 s`), and scrolling narration (`t=32 s`) with clean
  visuals.

## Next steps

- Move video conversion (`547` ticks/frame) and VDP1/VDP2 sync overlap to the
  slave SH-2 so Stage 1 avoids stalling the master SH-2 on display waits.
- Cache hot 68000 registers in locals inside segments/regions to cut the
  remaining `2,711` ticks/frame of translated-code time.
- Wire SCSP FM/PSG/DAC audio playback and run Stage 1 interactive gameplay
  checks.
