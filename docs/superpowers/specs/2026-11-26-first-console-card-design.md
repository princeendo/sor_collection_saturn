# First console card: instruments and relaxed-timing variants

Design, 2026-11-26. Status: approved by Colin, 2026-11-26; the T2 rule
was changed while planning (see "Relaxed timing"). It follows the
`SOR1-PROF` console result in
[EXP-0034](../../../research/experiments/EXP-0034/README.md). The session it
prepares is EXP-0035.

## Intent

The port runs exactly on the console, but its master SH-2 takes 1.4–1.7
times as long per frame as Mednafen predicts, and play slows down. 88% of
the extra time is in the translated game code. Large code that runs once
per frame is 1.6–1.7 times slower than in Mednafen; small hot routines are
1.2–1.3 times slower.

Three things stand in the way of fixing the speed:

- **No trustworthy clock off the console.** Every speed decision since
  EXP-0022 was scored by Mednafen. Several traded code size for fewer
  instructions, which may be wrong on the console.
- **A narrow console loop.** Each boot returns one photo.
- **An unmade engine choice.** Denser translation, threaded code and native
  routines rank differently depending on hardware costs we have not
  measured.

One console session should return those costs, a profile of the translated
code by region, and the first measure of what exact timing costs.

## Decisions made with Colin

- **Exact parity with the Genesis reference is a development tool, not a
  requirement of the shipped game**, within the limits below.
- **The first card carries both** the instruments and bench variants of the
  relaxed timing model ("one card, both").
- **The branch is merged to `main`** as work passes review (2026-11-26).
- **The Satiator library may be used** to write results to the SD card
  (2026-11-26). The screens stay complete; the file is an addition, and a
  small probe image checks the write path first. See the plan's Task 12.
- **Added while executing:** every bench image is scored in Mednafen's
  default and full cache modes; the card also carries an image with the
  second SH-2 stopped and a combined candidate (transfer timing with the
  second SH-2 stopped).

## Goals

1. Measure the console's cost of code fetch, data access and bus writes,
   beside Mednafen's and Ymir's figures for the same image.
2. Separate code-fetch cost from data eviction on the real workload.
3. Show where console time goes inside the translated code.
4. Measure what two relaxed timing models save on the console, and how far
   each moves the emulation from the exact one.
5. Test on the console whether `-Os` translated code is faster, against
   Mednafen's verdict (12% slower, EXP-0023).
6. Start the host work that needs no console.

## Non-goals

- Choosing or changing the engine (threaded code, native routines).
- Slave SH-2 work.
- Sound behaviour under slowdown.
- SoR2 and SoR3.
- Changing the playable image, except as a build of a variant.

## Anti-goals

- A variant that changes the game without a measured distance from the
  exact emulation.
- Losing the exact mode.
- An image that writes the console's backup RAM.
- A console session that takes Colin more than about 30 minutes.
- An image whose result depends on an unverified facility (SD writes).

## Limits for relaxed timing

- **Speed:** let the delay rate be refresh delay cycles divided by
  instruction cycles executed. Time the CPU is halted (DMA) or stopped is
  in neither term. The exact mode's rate over the USA route is the
  reference rate, about 1.5%. In a relaxed mode, the rate in every frame of
  both routes is within 0.5 percentage points of it. This is a pass/fail
  rule, checked by the distance tool. The exact mode's own spread of
  per-frame rates is reported beside it.
- **Lateness:** a slice ends at most 100 cycles (about a fifth of a
  scanline) after its exact end.
- **Exact mode stays** the default of the host tools and a build option of
  every image. Each relaxed mode can be selected by itself.
- **Distance is reported** for each switch (see "Distance report").
- Raster effects in SoR2 or SoR3 reopen the lateness rule for those games.

## Constraints

- Mednafen 1.32.1 stock, quiet profile, `-sound.volume 0`, one instance at
  a time (AGENTS.md, [mednafen.md](../../mednafen.md)).
- Saturn builds read the live tree. One build chain at a time; no edits to
  `src/mdrt`, `saturn/port`, `tools/m68k/aot_recomp.py`, `build.sh` or
  `run_bench.sh` while one is queued. Subagents that write code work in
  their own git worktrees.
- High WRAM has about 10 KiB free in the bench image (end `0x060F5800`,
  limit `0x060F8000`). New buffers go in Low WRAM (`0x00210000` is free in
  builds without `BENCH_DUMP`).
- The BIOS does not save MACH/MACL around SCU interrupts. Any new interrupt
  handler saves every register it uses, MACH/MACL included.
- Images carrying the cartridge stay out of version control. Record each
  BIN's SHA-256.
- Reused outside code is recorded in [references.md](../../references.md)
  with source, revision, license and local changes.

## Approaches

| Approach | What it is | Trade-off |
| --- | --- | --- |
| A. Instruments first | The first card measures only; the port does not change until the numbers are in. | The engine choice is made with data, but a session passes with no speed result. |
| B. Relaxed timing first | Change the translator now and score variants on the console in batches. | Fastest visible gain, but every score costs a boot, the cause stays unknown, and the engine choice stays a guess. |
| **C. One card, both** (chosen) | The first card carries the instruments and two relaxed-timing variants. | One session returns constants, a profile and a first saving. More to build before the first boot, and 6–9 boots in the session. |

Colin chose C. Relaxed timing is the change most likely to be right
whatever the constants are: it removes time checks from the hot path. The
image has 3,895 of them for 6,000 translated instructions, and the refresh
rule takes a cold path about 1,000 times per busy frame.

## The card

Every image ends on one screen made to be photographed. Sprites of the last
game frame cover the right half of the screen, so lines stay short or the
screen is cleared first (builder's choice).

| Image | Purpose | Boots |
| --- | --- | ---: |
| `HW-COST` | Hardware cost microbenchmarks | 1 |
| `SOR1-SAMP` | Route benchmark, exact timing, with the sampling profiler | 1 |
| `SOR1-CACHE` | Route benchmark under four cache settings | 1 (or 4) |
| `SOR1-T1` | Route benchmark, bulk refresh | 1 |
| `SOR1-T2` | Route benchmark, bulk refresh and time tests at control transfers | 1 |
| `SOR1-OS` | Route benchmark, exact timing, translated code built with `-Os` | 1 |

`SOR1-T1`, `SOR1-T2` and `SOR1-OS` are built as `SOR1-PROF` was
(`PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1`, no
`BENCH_DUMP`), so their window table and profile slots compare with the
console `SOR1-PROF` result directly. `SOR1-T1` and `SOR1-T2` also carry
`BENCH_CHECK=1` against their own host reference; if the report does not
fit one screen with the profile, the check result is reduced to one line.

### `HW-COST`

A standalone image with no cartridge data, so its source is tracked and it
builds without proprietary input. It lives beside the existing diagnostics.

- Timer: FRT at clock/8 for resolution, extended across overflows.
- Each row runs enough repetitions for a count of several thousand ticks,
  and reports SH-2 cycles per unit with two decimals.
- The cache is purged before each row.

Rows:

| Group | Rows | Gives |
| --- | --- | --- |
| Calibration | A register-only loop of known cycle count | The clock, and the harness overhead |
| Code fetch | A straight-line run of register-only instructions, long enough never to repeat a line, against the same instructions in one 16-byte loop. In High WRAM and Low WRAM, at cached and cache-through addresses | Line-fill cost and uncached fetch cost per instruction |
| Data read | 32-bit reads, sequential over 64 KiB against repeated within 1 KiB. High WRAM, Low WRAM, cached and cache-through | Read miss cost |
| Data write | 32-bit and 8-bit stores, sequential over 64 KiB against repeated within 1 KiB. High WRAM and Low WRAM | Store cost, with and without a cached line |
| B-bus stores | 16-bit stores to VDP2 VRAM, VDP1 VRAM and sound RAM | Bus write cost |
| Interference | The straight-line code run touching a 64-byte data block every few lines, under normal, data-replace-disabled and instruction-replace-disabled settings | What code and data cost each other in the shared cache |

Two screens paged with the pad are acceptable if the rows do not fit one.

The same BIN runs in Mednafen and in Ymir. The record holds a table of
console, Mednafen and Ymir figures per row.

### Sampling profiler (`SOR1-SAMP`)

- The image is built as `SOR1-BENCH3` was, without `MDRT_PROFILE`, so the
  profile slots' timer reads do not distort the histogram. Its baseline is
  the console `SOR1-BENCH3` result (combat 2,664 ticks per frame).
- An FRT output-compare interrupt fires every 37 FRT/128 ticks (about 95
  samples per frame) during the combat window. It does not clear the
  counter, which the benchmark also reads.
- The handler records the interrupted PC in a histogram of 64-byte buckets
  covering the program image, plus one bucket for any other address. The
  histogram is in Low WRAM.
- The final screen shows:
  - total samples;
  - samples by class: translated regions, interpreter, bus and VDP,
    video conversion, sound, other;
  - the regions with the most samples, as many as fit, each with its region
    number and count.
- The host maps region numbers to 68000 address ranges with the same
  build's symbol table.
- The same BIN in Mednafen gives Mednafen's histogram. The record compares
  the two per class and per region.
- The window table is reported too; it is expected to be a few percent
  above `SOR1-BENCH3`'s.

### Cache settings (`SOR1-CACHE`)

The route under four settings of the SH-2 cache control register, using
the pinned SDK's `cpu_cache_repl_disable`, `cpu_cache_way_mode_set` and
`cpu_cache_purge`:

1. normal (four-way);
2. data replace disabled: the cache holds code only;
3. instruction replace disabled: the cache holds data only;
4. two-way mode (half the cache).

- Preferred form: one image that runs the route four times, resetting the
  emulated system between runs, and shows step ticks per window for each
  setting with each run's work RAM digest.
- This form is used only if every run reproduces `20D29C91` in Mednafen.
  Otherwise build four images with a `BENCH_CCR` switch.
- The settings' semantics are checked against the SH7604 hardware manual
  and cited in the record.

Reading: if setting 2 is faster than normal, data is evicting code. If
setting 3 is not much slower than normal, the cache already does little
for code. Setting 4 shows how sensitive the workload is to cache size.

### Relaxed timing (`SOR1-T1`, `SOR1-T2`)

One switch, `MDRT_TIMING`, with values `exact` (default), `bulk` and
`transfer`. It applies to the interpreter, the translator, the kernels and
the idle fast-forward alike, on the host and the Saturn.

**`bulk` (T1).** The 2-cycle bus refresh delay is no longer charged at
instruction fetches. The delay is charged in bulk, away from the hot path,
in proportion to the instruction cycles executed, with the remainder
carried forward, so that the speed limit holds. Translated code drops
the refresh deadline; its time limit is the slice budget alone.

**`transfer` (T2).** `bulk`, and the slice budget is tested only:

- at 68000 control-transfer instructions, taken or not (`Bcc`, `DBcc`,
  `BRA`, `BSR`, `JSR`, `JMP`, `RTS`, `RTE`, `RTR`, `TRAP`);
- after instructions that write SR, and after `STOP`.

A bus access that asks for the slice to end (a VDP register write that
raises an interrupt, a DMA start) is honoured at the next test point, not
after its own instruction. Time itself is still brought up to date at
every bus access.

*Changed while planning, 2026-11-26.* The first version also tested after
every access that can end a block today. Most 68000 memory instructions
can reach such an address through a register, so that rule would have
kept a test after nearly every memory instruction and T2 would have saved
little over T1. Honouring bus requests at the next control transfer stays
inside the lateness limit.

The rule is a property of the 68000 program, not of what the translator
covered. The interpreter follows the same rule, so host and Saturn stay
identical for any translation coverage. A slice that runs past its budget
carries the overrun into the next slice.

- The host reports the distribution of overruns on the routes. If the
  largest exceeds 100 cycles, straight-line runs get static test points
  from a table of 68000 addresses used by both the interpreter and the
  translator, until it does not.
- Interrupt sampling rules (EXP-0019) are unchanged.

**Verification of each mode.**

- Host: `run_mdrt` runs the 2,580-frame USA route in the mode and writes
  its work RAM trace. `tools/saturn/bench_check.py` makes the image's check
  table from it.
- Saturn in Mednafen: all 258 checks pass against that table, and the
  final digest matches the host's for the mode.
- The exact mode still gives `20D29C91`, 29,947,588 instructions and
  330,144,588 cycles on host and Saturn, and the existing tests pass.

### Distance report

A host tool compares a relaxed mode with the exact mode on two routes:

- **USA:** the 2,580-frame route (`ntsc-u`). Its first 1,920 frames are
  the EXP-0004 route, which the 17 screenshot checkpoints are defined on.
- **Japan:** the same first 1,920 frames of input under `ntsc-j`
  (EXP-0005), with the same 17 checkpoints.

For each route it reports:

- the first frame whose work RAM differs, and the number of frames that
  differ;
- instructions per route and per benchmark window;
- lag frames per window (frames in which the game never reaches its idle
  loop);
- the 17 screenshot checkpoints, as pixel differences;
- the largest slice overrun (T2).

If a relaxed mode changes play enough that a benchmark window's
instruction count moves by more than 3%, the record says so beside that
window's console figure: the window is then a different workload.

### `SOR1-OS`

The existing `AOT_OPT=Os` switch on the exact build. No new code.

## Before the card goes to Colin

- Every image has run in Mednafen. Exact-mode images reproduce the
  reference digests; relaxed images pass their checks.
- `HW-COST` has also run in Ymir.
- The EXP-0035 record has a session sheet: boot order, what to photograph
  for each image, Mednafen's values, and room for the console's.
- The card folder is `build/hardware-card-035/`, one subfolder per image,
  with `SHA256SUMS`.

## After the session

The record compares console and Mednafen figures for every image. With
those in hand, Colin and Claude choose the next project: denser
translation, threaded code, or native routines. This design does not
commit to one.

## Host tracks, alongside

Each is self-contained and checked mechanically, and suits an Opus 5.5
subagent in its own worktree. None gates the card. Subagents do not run
Saturn builds or Mednafen; this session queues those.

| Track | Output | Done when |
| --- | --- | --- |
| H1. Function replay harness | A host tool that captures entry states of a 68000 routine from a route, then runs a replacement against the interpreter and compares registers, work RAM and cycles at exit | It replays one existing kernel's routine over a full route with zero differences, and reports a seeded fault |
| H2. Music driver census | The driver's share of instructions and cycles per frame in the combat window, and the work RAM addresses it reads and writes against those the rest of the game does | A record with the share and the overlap list |
| H3. Heavier route | A scripted extension of the route into the busy part of Stage 1, including the police special, chosen by host instruction counts per frame | A span table, its host digests, and its instructions per frame beside the combat window's |
| H4. Predictor candidates | From source: how Mednafen 1.32.1 and Ymir time instruction fetch and cache misses, and what it would take to make either model the cache fully | A record with file and line citations and a build recipe; this session then scores candidates against the console numbers |
| H5. Satiator SD writes | Whether a program booted from a disc image can write a file to the card, from the published Satiator sources | A record with source, revision and license, and a minimal test image if it looks possible |
| H6. Chaos build | A Mednafen-only switch with three parts. (1) Scrambling SCU wrappers: in place of the MACH/MACL guard, each BIOS-dispatched SCU handler's wrapper overwrites MACH/MACL before it returns, which forces the EXP-0034 fault in Mednafen. (2) Jitter: the profiler's timer interrupt fires at varying intervals; its handler saves everything, as the constraints require. (3) A stack watermark on the final screen | The exact route fails its checks with the scrambling wrappers, and passes with the guard under jitter |

If H3 is ready before the card is built, its window is added to the bench
variants. If H5 succeeds, later images may also write their results to the
card; no image on this card depends on it.

## Left to the builder

- The exact FRT interrupt setup, its priority and the handler's assembly.
- How buckets are attributed to regions on the console.
- The fixed-point form of the bulk refresh allotment, and how DMA and
  display-off lines are treated, within the speed limit.
- Screen layouts.
- Repetition counts and instruction mix of the `HW-COST` rows.
- Whether `SOR1-CACHE` is one image or four, by the rule above.
- Build switch names beyond `MDRT_TIMING`.
- Experiment numbers for the host tracks.

## Claude's calls, for Colin to check

- The speed limit and lateness limit (100 cycles). The speed limit is
  stated as a refresh delay rate per frame, within 0.5 percentage points of
  the exact mode's, so it can be checked even when a relaxed run's frames
  no longer do the same work as the exact run's. Both limits are settled
  when this design is approved; T2's static test points are built only if
  the measured overrun exceeds 100 cycles.
- `SOR1-SAMP` is built without the profile slots and compared with
  `SOR1-BENCH3`.
- The chaos build proves the checks catch a MACH/MACL fault by forcing one;
  the timer interrupt only adds jitter.
- T2 tests time at 68000 control transfers, not at translator block ends,
  so the reference does not depend on translation coverage.
- A scripted heavier route first; a recording of real play later.
- `SOR1-OS` rides on this card because it costs nothing to build.
- The cache-setting run is one image if it reproduces the digest.
- The slave SH-2 move is deferred; the profile caps it at about 10%.
