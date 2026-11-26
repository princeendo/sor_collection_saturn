# `HW-COST`: SH-2 cost microbenchmarks (EXP-0035)

This section belongs in the EXP-0035 record. It covers the standalone
`HW-COST` image, which measures what the master SH-2 pays to fetch code,
read and write data, and store to the B-bus. The same BIN ran in Mednafen
1.32.1 in its default cache mode, in Mednafen with full cache emulation
(`-ss.dbg_cem full`), and in Emir 0.4.0. The console column is left empty
for the hardware session.

The port runs 1.4–1.7 times slower on the console than Mednafen's default
timing predicts ([EXP-0034](../EXP-0034/README.md)).
[EXP-0039](../EXP-0039/README.md) read how both emulators time the cache.
This image measures the costs themselves.

## Image

- Source: `saturn/hwcost/` (`main.c` holds setup, the row table and the
  two screens; `rows.c` holds the measured loops, the timing harness and
  the text formatting). Host tests: `tests/c/test_hwcost_format.c`, run by
  `tests/unit/test_mdrt_c_suite.py`.
- Product ID `T-99901G` (Yaul's default), title `SATURN HW COST EXP-0035`.
  There is no cartridge or other input data. The image builds from the
  repository alone.
- At boot the image runs every row once, with interrupts masked
  throughout, before the text screen is set up. The sound CPU is stopped
  (`SNDOFF`), the slave SH-2 is idle, and `vdp2_tvmd_display_clear()` has
  been called in `user_init` (whether VDP2 has already stopped the display
  when the rows run is not verified).
- Screen 1/2 shows SH-2 cycles per unit with two decimals. Screen 2/2 shows
  each row's total FRT ticks, its empty-loop ticks and its largest chunk in
  ticks. Any pad 1 button switches screens. They also switch by themselves
  every 300 VBlanks (about 5 s).

## Measurement rules

- The FRT runs at clock/8: one tick is 8 SH-2 cycles.
- Each row runs in chunks. Before a chunk the counter is set to 0 and
  `FTCSR.OVF` and `CCLRA` are cleared. A chunk that reads more than 60,000
  ticks, or that sets `OVF`, makes the row show `OVF`. The largest chunk
  in any run here was 18,166 ticks (`CODE LO CT`, Mednafen full).
- Before each row the cache is set to four-way with both replacements
  enabled (`cpu_cache_way_mode_set(CPU_CACHE_MODE_4_WAY)`), then the row's
  own setting is applied and the cache purged. The row's empty version runs
  first. The cache is purged again, then the row runs. Afterwards the
  normal setting is restored and the cache purged.
- Result = (row ticks − empty ticks) × 8 ÷ units, rounded to 0.01.
- The empty version makes the same calls with the same loop control but
  does no measured work: the same `dt`/`bf` (and `add` of the pointer) loop
  for data rows, the `dt`/`bf` loop for `CODE HOT`, an immediate return for
  `CAL LOOP`, and the run's own closing `rts` for the code runs.
- Every hand-written loop is assembly, starts on a 16-byte line and has its
  loop label at its entry.

## Rows

| Label | What runs | Chunks | Unit (count) |
| --- | --- | --- | --- |
| `CAL LOOP` | `1: dt r5; bf 1b`, 25,000 iterations per chunk | 4 | iteration (100,000) |
| `CODE HOT` | `1: add #1,r0` ×4; `dt r5; bf 1b` (12 bytes inside one 16-byte line), 4,096 iterations | 1 | `add` (16,384) |
| `CODE HI` | 16,384 `add #1,r0` straight, then `rts; nop`, in High WRAM (32 KiB `.bss` buffer), one pass per chunk | 8 | instruction (131,072) |
| `CODE HI CT` | The same run called through its `0x20000000` address | 1 | instruction (16,384) |
| `CODE LO` | The run copied to Low WRAM `0x00220000` | 8 | instruction (131,072) |
| `CODE LO CT` | Low WRAM run through `0x20220000` | 1 | instruction (16,384) |
| `RD HI SEQ` | `mov.l @(disp,r4),rN` ×16 per 64 bytes, 16 KiB per chunk over a 64 KiB High WRAM buffer | 4 | read (16,384) |
| `RD HI HOT` | The same loads over the first 1 KiB, 16 times per chunk | 4 | read (16,384) |
| `RD LO SEQ`, `RD LO HOT` | As above at Low WRAM `0x00230000` | 4 | read (16,384) |
| `RD HI CT`, `RD LO CT` | `SEQ` through the cache-through addresses | 4 | read (16,384) |
| `WR32 HI SEQ`, `WR32 HI HOT`, `WR32 LO SEQ`, `WR32 LO HOT` | `mov.l r0,@(disp,r4)` ×16 per 64 bytes, shaped as the reads | 4 | store (16,384) |
| `WR8 HI SEQ`, `WR8 LO SEQ` | `mov.b r0,@(disp,r4)` ×16 per 16 bytes, 4 KiB per chunk over 64 KiB | 16 | store (65,536) |
| `WR VDP2` | `mov.w r0,@(disp,r4)` ×16 per 32 bytes, 8 KiB per chunk, VDP2 VRAM `0x25E40000` | 4 | store (16,384) |
| `WR VDP1` | As `WR VDP2` at VDP1 VRAM `0x25C40000` | 4 | store (16,384) |
| `WR SND` | As `WR VDP2` at sound RAM `0x25A10000`, sound CPU off | 4 | store (16,384) |
| `MIX NORM` | A second 32 KiB High WRAM run whose every 16th instruction is `mov.l @(disp,r4),r1`, stepping through a 64-byte block; normal cache | 8 | instruction (131,072) |
| `MIX OD` | The same with data replacement disabled (`cpu_cache_repl_disable(CPU_CACHE_TYPE_D)`) | 8 | instruction (131,072) |
| `MIX ID` | The same with instruction replacement disabled (`CPU_CACHE_TYPE_I`) | 8 | instruction (131,072) |

`CODE HOT` departs from the plan's "16-byte loop": 16,384 is a power of
two and a 16-byte loop holds at most six `add`s, so the loop holds four
`add`s and its control in 12 bytes of one line.

### Calibration loop

The `hwcost_cal` routine as linked (`saturn-hwcost.dis`):

```text
06004080 <_hwcost_cal>:
 6004080:	45 10       	dt	r5
 6004082:	8b fd       	bf	6004080 <_hwcost_cal>
 6004084:	00 0b       	rts
 6004086:	00 09       	nop
```

`CAL LOOP` should read 4.00 if `dt` takes 1 cycle and a taken `bf` 3,
with the loop's line in the cache. Both emulators' instruction tables give
those figures ([EXP-0039](../EXP-0039/README.md) cites Ymir's `BT` taken
= 3), and all three runs read 4.00. The SH-1/SH-2 programming manual's
execution-state table was not read in this session (the copies found
online could not be rendered here). The console's figure is **Supported**,
not confirmed, until the hardware column is filled.

## Build and run

From the worktree or repository root, with Docker running:

```sh
./saturn/hwcost/build.sh
```

The script prints its build folder. The figures below came from
`build/saturn-hwcost.lrKOJk`. A second build gave the same BIN.

| File | SHA-256 |
| --- | --- |
| `saturn-hwcost.iso` | `636d42e50f29a889dd7f069a360fb54febd7b8a73212b09604571f057e58c2a4` |
| `saturn-hwcost.cue` (cooked) | `41ef5b1e9a4ee91f6e65442cf28c0621f9c9ad3de5df78c5bde576b2a08e401b` |
| `satiator/saturn-hwcost.bin` (MODE1/2352) | `6fc2b485363eb2455348bef5dd80f92872fbefa0422d7657d0211e8b0322caaf` |
| `satiator/saturn-hwcost.cue` | `230b1f7e32619857ee4f0b5307a9f06508831f68c1a6831f5bb8189de2449fee` |
| `mpr-17933.bin` (BIOS, both emulators) | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |

Tools: Yaul 1.0.0, GCC 11.2.0 `sh2eb-elf` and xorriso 1.5.4 from the pinned
image `docker.io/ijacquez/yaul@sha256:68f7dc6f…9e9104`; Mednafen 1.32.1
(Homebrew, `/opt/homebrew/bin/mednafen`); Emir 0.4.0
(`ymir_libretro.dylib` SHA-256 `7ca07722…abeda644`, as in
[EXP-0015](../EXP-0015/README.md)); ffmpeg 9.0.1; Apple clang 21.0.0;
macOS 26.7.3 (25G342).

Mednafen, default mode (log: `CPU Cache Emulation Mode: Data only`):

```sh
FRAME_TIMES="12 14 16 18 20 22 24 26 28" tools/saturn/run_bench.sh \
  build/saturn-hwcost.lrKOJk local/mdrt/exp35/raw hwcost-mdf-default 30
```

Mednafen, full cache emulation (the script stops unless the log shows
`CPU Cache Emulation Mode: Full`):

```sh
FRAME_TIMES="12 14 16 18 20 22 24 26 28" saturn/hwcost/run_cemfull.sh \
  build/saturn-hwcost.lrKOJk local/mdrt/exp35/raw hwcost-mdf-full 30
```

`saturn/hwcost/run_cemfull.sh` is `tools/saturn/run_bench.sh` with the one
added option and the log check; the shared script takes no extra options.
Both use the quiet profile with `-sound 1 -sound.volume 0`, North American
region. In each run the frames at 12–16 s and 22–26 s show screen 1/2, and
18–20 s and 28 s show screen 2/2.

Emir, with the EXP-0015 frontend and its settings (North America, SH-2
cache enabled, 100% SH-2 clock, no cartridge, unthreaded VDP1, VDP2 and
SCSP), the same BIOS menu input, then six 150-frame spans:

```sh
tool=local/mdrt/exp35/raw/hwcost-emir-tool
mkdir -p "$tool"
clang -std=c11 -Wall -Wextra -Werror -O2 \
  -I local/retroarch/genesis/core-src/libretro/libretro-common/include \
  research/experiments/EXP-0015/step_emir.c "$core_dir/ymir_libretro.dylib" \
  "-Wl,-rpath,$core_dir" -o "$tool/step_emir"
run=$(mktemp -d "$PWD/local/mdrt/exp35/raw/hwcost-emir.XXXXXX")
ln -s "$PWD/local/mednafen/saturn/firmware/mpr-17933.bin" "$run/mpr-17933.bin"
"$tool/step_emir" "$PWD/build/saturn-hwcost.lrKOJk/satiator/saturn-hwcost.cue" "$run" \
  420:- 2:R 15:- 2:A 95:- 2:A 100:- 2:L 30:- 2:A 180:- 2:S 900:- \
  150:- 150:- 150:- 150:- 150:- 150:-
```

`core_dir` is the absolute folder of the verified dylib. Frames 1752, 2202
and 2352 show screen 2/2; 1902, 2052 and 2502 show screen 1/2.

Each configuration ran twice. Both runs gave byte-identical screens
(Mednafen PNG captures, Emir PPMs). Every screen 1 figure was checked
against the screen 2 ticks by recomputing it.

## Results

SH-2 cycles per unit. Evidence tier **Saturn emulator** for the three
emulator columns: **Confirmed** for this BIN and these settings.

| Row | Mednafen default | Mednafen full | Emir | Console |
| --- | ---: | ---: | ---: | ---: |
| `CAL LOOP` | 4.00 | 4.00 | 4.00 | |
| `CODE HOT` | 1.00 | 1.00 | 1.00 | |
| `CODE HI` | 1.00 | 1.98 | 1.00 | |
| `CODE HI CT` | 1.00 | 5.19 | 1.00 | |
| `CODE LO` | 1.00 | 8.19 | 1.00 | |
| `CODE LO CT` | 1.00 | 8.87 | 1.00 | |
| `RD HI SEQ` | 3.05 | 3.27 | 1.25 | |
| `RD HI HOT` | 1.52 | 1.52 | 1.00 | |
| `RD LO SEQ` | 15.32 | 15.85 | 1.75 | |
| `RD LO HOT` | 1.71 | 1.72 | 1.01 | |
| `RD HI CT` | 8.97 | 9.01 | 2.00 | |
| `RD LO CT` | 15.73 | 16.50 | 4.00 | |
| `WR32 HI SEQ` | 3.95 | 4.24 | 2.00 | |
| `WR32 HI HOT` | 4.12 | 4.74 | 2.00 | |
| `WR32 LO SEQ` | 14.22 | 15.32 | 4.00 | |
| `WR32 LO HOT` | 14.32 | 15.79 | 4.00 | |
| `WR8 HI SEQ` | 3.96 | 4.24 | 2.00 | |
| `WR8 LO SEQ` | 7.16 | 8.24 | 2.00 | |
| `WR VDP2` | 5.26 | 5.16 | 2.00 | |
| `WR VDP1` | 10.68 | 10.83 | 2.00 | |
| `WR SND` | 18.68 | 18.68 | 2.00 | |
| `MIX NORM` | 1.06 | 2.11 | 1.00 | |
| `MIX OD` | 1.50 | 2.68 | 1.06 | |
| `MIX ID` | 1.06 | 5.50 | 1.00 | |

No row showed `OVF`. `CODE HOT` is below `CODE HI` only in Mednafen full;
in the other two configurations both read 1.00, because neither charges for
instruction fetch.

Screen 2/2 (FRT ticks: row, empty, largest chunk):

| Row | Mednafen default | Mednafen full | Emir |
| --- | --- | --- | --- |
| `CAL LOOP` | 50018 / 20 / 12505 | 50021 / 23 / 12508 | 50014 / 17 / 12504 |
| `CODE HOT` | 4100 / 2053 / 4100 | 4107 / 2059 / 4107 | 4100 / 2052 / 4100 |
| `CODE HI` | 16423 / 40 / 2053 | 32534 / 43 / 4071 | 16418 / 33 / 2053 |
| `CODE HI CT` | 2053 / 5 / 2053 | 10632 / 9 / 10632 | 2053 / 4 / 2053 |
| `CODE LO` | 16422 / 40 / 2053 | 134294 / 49 / 17014 | 16418 / 33 / 2053 |
| `CODE LO CT` | 2053 / 5 / 2053 | 18166 / 9 / 18166 | 2052 / 4 / 2052 |
| `RD HI SEQ` | 6905 / 659 / 1727 | 7370 / 663 / 1849 | 3216 / 656 / 804 |
| `RD HI HOT` | 3848 / 726 / 1000 | 3852 / 731 / 1003 | 2780 / 723 / 701 |
| `RD LO SEQ` | 32039 / 659 / 8042 | 33130 / 663 / 8606 | 4240 / 654 / 1060 |
| `RD LO HOT` | 4239 / 728 / 1391 | 4253 / 731 / 1404 | 2795 / 722 / 717 |
| `RD HI CT` | 19023 / 660 / 5405 | 19120 / 665 / 5038 | 4752 / 656 / 1188 |
| `RD LO CT` | 32876 / 658 / 8440 | 34450 / 665 / 9411 | 8847 / 656 / 2212 |
| `WR32 HI SEQ` | 8758 / 659 / 2191 | 9353 / 664 / 2341 | 4752 / 656 / 1188 |
| `WR32 HI HOT` | 9167 / 728 / 2544 | 10445 / 733 / 3388 | 4819 / 723 / 1205 |
| `WR32 LO SEQ` | 29790 / 659 / 7707 | 32045 / 665 / 8714 | 8848 / 654 / 2212 |
| `WR32 LO HOT` | 30056 / 728 / 7943 | 33060 / 731 / 9279 | 8915 / 722 / 2229 |
| `WR8 HI SEQ` | 35053 / 2626 / 2200 | 37387 / 2637 / 2343 | 19008 / 2622 / 1188 |
| `WR8 LO SEQ` | 61272 / 2634 / 4357 | 70181 / 2640 / 6270 | 19007 / 2622 / 1188 |
| `WR VDP2` | 11424 / 657 / 2949 | 11221 / 663 / 2809 | 4752 / 656 / 1188 |
| `WR VDP1` | 22542 / 660 / 5636 | 22840 / 660 / 5713 | 4752 / 656 / 1188 |
| `WR SND` | 38916 / 659 / 9729 | 38924 / 663 / 9736 | 4752 / 656 / 1188 |
| `MIX NORM` | 17450 / 40 / 2184 | 34569 / 46 / 4877 | 16419 / 33 / 2053 |
| `MIX OD` | 24616 / 40 / 3078 | 43988 / 43 / 6752 | 17442 / 34 / 2181 |
| `MIX ID` | 17465 / 55 / 2186 | 90344 / 285 / 14395 | 16420 / 33 / 2053 |

Raw evidence (untracked): `local/mdrt/exp35/raw/hwcost-mdf-default.IdRhS1`
and `.XE5qps`, `hwcost-mdf-full.r8qgET` and `.GT3oOI`,
`hwcost-emir.KwxUmK` and `.QX1TLF`. Earlier runs of a first build, whose
`CAL LOOP` ran as one 50,000-tick chunk, are in `hwcost-mdf-default.O0L91J`
and `hwcost-mdf-full.EVrSDW`. That margin to 60,000 was too thin for a
console that might run the loop slower, so the row was split into four
chunks.

## Interpretation

Evidence labels follow the [research protocol](../../../docs/research_protocol.md).
Statements about what the emulators do are **Confirmed** at the **Saturn
emulator** tier for this BIN. Statements about why are **Supported** by
the source reading in EXP-0039 unless marked otherwise. Nothing here is
known about the console yet.

- **`CAL LOOP`, `CODE HOT`.** All three agree: 4 cycles per `dt`/`bf`
  iteration and 1 cycle per cached `add`. The harness and its overhead
  subtraction behave the same in all three.
- **Code fetch (`CODE HI`, `CODE HI CT`, `CODE LO`, `CODE LO CT`).** This
  is the largest disagreement. Mednafen default and Emir charge nothing for
  fetch: 1.00 everywhere, matching EXP-0039 (Mednafen fetches from host
  memory; Ymir never charges fetch time). Mednafen full charges about 7.9
  extra cycles per 16-byte High WRAM line (1.98), 4.2 per instruction
  through the cache-through High WRAM address, about 57 per Low WRAM line
  (8.19) and 7.9 per instruction cache-through in Low WRAM. These match
  EXP-0039's reading of a 7-cycle High WRAM burst and a 56-cycle Low WRAM
  fill. Which of these the console matches is the main question for the
  hardware column.
- **Data reads.** Mednafen's two modes agree within about 7%, as expected:
  the data cache is modelled in both. Emir charges far less: a missed line
  costs one 2-cycle (High) or 4-cycle (Low) access instead of a fill
  (`RD HI SEQ` 1.25 against 3.05; `RD LO SEQ` 1.75 against 15.32), and a
  cache-through read 2 or 4 cycles against 9 or 16. Mednafen also charges
  about half a cycle more per read that hits (`RD HI HOT` 1.52 against
  1.00); the cause was not traced (**Hypothesis**: contention between the
  load's memory access and the instruction fetch).
- **Data writes.** Mednafen charges about 4 cycles per 32-bit High WRAM
  store, about 14–16 per 32-bit Low WRAM store and about 7–8 per byte in
  Low WRAM. Emir charges a flat 2 (High WRAM, all sizes; Low WRAM bytes)
  or 4 (Low WRAM 32-bit). `HOT` and `SEQ` stores cost about the same in
  every configuration, consistent with a write-through cache that never
  allocates on a store. Mednafen full is 7–15% above default on stores,
  not traced (**Unknown**).
- **B-bus stores.** Mednafen charges 5.2 (VDP2), 10.7–10.8 (VDP1) and 18.7
  (sound RAM) cycles per 16-bit store in back-to-back runs, from its
  per-region write-recovery waits. Emir charges 2 for all three. The
  display state during these rows is not verified (see Image), which may
  matter on the console for VDP2 VRAM.
- **Interference (`MIX`).** In Mednafen default the code costs nothing, so
  `MIX NORM` (1.06) is the loads alone and `MIX ID` equals it: instruction
  replacement has no effect when fetches never use the cache, as EXP-0039
  predicted. `MIX OD` (1.50) shows each load going to the bus (about 7
  extra cycles per load). Mednafen full: `MIX NORM` 2.11 is `CODE HI` plus
  the loads, `MIX OD` adds the uncached loads (2.68), and `MIX ID` (5.50)
  fetches every instruction from the bus, close to `CODE HI CT` (5.19) plus
  the loads. Emir honours OD only as one 2-cycle access per load (1.06)
  and shows no effect of ID.

## Unknown

- All console figures, including whether `CAL LOOP` reads 4.00 there.
- Whether the display was already off when the B-bus rows ran, and what
  VDP1 was doing; both may affect `WR VDP2` and `WR VDP1` on the console.
- Why Mednafen charges about 0.5 cycle more per hitting load, and why its
  full mode adds 7–15% to stores.
