# EXP-0035 — Relaxed 68000 timing modes and the first console card

PORT-001, 2026-11-26. This record holds the distance of the two relaxed
timing modes from the reference, the cost of Mednafen's full cache mode
against the console, and a pointer to the hardware cost image. Later tasks
of the experiment add their results here.

## Hypothesis: relaxed timing stays close enough to exact

The port cannot afford the exact mode's per-instruction refresh test. The
`bulk` mode charges the refresh in bulk (2 cycles per 128 instruction cycles,
`M68K_BULK_PERIOD`). The `transfer` mode also tests the cycle budget only at
control transfers, so translated code runs whole blocks.

Predicted result (Hypothesis):
1. **Speed.** In each relaxed mode, every frame's delay rate (`delay_cycles`
   over `insn_cycles`) is within 0.005 of the exact run's rate over the USA
   route.
2. **Lateness.** In transfer mode the most a run goes past the cycle where
   a bulk run would stop (`lateness_max`) is at most 100 cycles.
3. **Health.** No run faults. In each run the last window has fewer lag frames
   than frames.

The 3% limit on a window's instruction change and the work RAM and pixel
differences are reported, with no limit.

## Setup

- **Tool revision.** Branch `exp-0035-console-card` at `da73453`, plus the
  commit that adds this record (it also adds the `held` counter described
  below). The transfer runs were redone at `6c801d0`, which adds static test
  points (see "Static test points"). Host: macOS, clang `-O2`.
- **Input.** `local/inputs/streets-of-rage-world.gen` (the world cartridge).
- **Routes.** The span strings are in `tools/mdrt/route_parity.sh`.
  - USA: `ntsc-u`, 2,580 frames (the base route and its `--combat` spans).
    Window ends 360, 1100, 1920, 2580.
  - Japan: `ntsc-j`, the base route's 1,920 frames only. Window ends 360,
    1100, 1920.
- **Build.** The interpreter build, with the translated-code hooks off:
  `clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_IRQ_LOST
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c
  src/mdrt/md_render.c src/mdrt/md_dac.c -o interp`.
  `--timing-stats` and the complete `lateness_max` need this build. The
  transfer runs used the same build with the static test point table
  linked in: `python -m tools.m68k.test_points ROM --profile
  saturn/port/sor1_aot_profile.txt > test_points.c`, then the same command
  with `-DMDRT_TEST_POINTS` and `test_points.c` added. The table is ignored
  in exact and bulk mode.
- **Runs.** Six runs (two routes, three modes), each with
  `interp --timing MODE --wram-trace wram.trace --timing-stats timing.stats
  REGION ROM DIR SPANS`. The summary line went to `run.out`. They are in the
  ignored folder `local/mdrt/exp35/dist/<route>-<mode>/`; the work RAM traces
  (about 170 MB each on the USA route) were deleted after the reports used
  them. For the transfer reports with static test points both exact runs
  were made again (their `run.out` and `timing.stats` matched the first
  runs byte for byte). The transfer runs without static test points are in
  `<route>-transfer.before-5b/`.
- **Reports.**
  `python -m tools.mdrt.timing_distance --exact DIR --mode DIR --windows W
  --reference-stats local/mdrt/exp35/dist/usa-exact/timing.stats`. The
  reference rate is the USA exact run's for both routes. The report exits 1
  when a limit fails. Raw output: `local/mdrt/exp35/dist/report-*.md`.
- **Instructions per window.** The timing stats hold instruction cycles per
  frame, not instruction counts. The windows' "insn cycles" rows use them.

### Summary lines

```
usa exact:    mdrt ntsc-u, 2580 frames, 29947588 insns, 330144588 cycles, 2115513 DMA B, ..., vdp=0CC2B1CC, timing=exact, faulted=0
usa bulk:     mdrt ntsc-u, 2580 frames, 29934375 insns, 330144576 cycles, 2115513 DMA B, ..., vdp=0CC2B1CC, timing=bulk, faulted=0, lateness_max=0
usa transfer: mdrt ntsc-u, 2580 frames, 29934401 insns, 330144588 cycles, 2115513 DMA B, ..., vdp=0CC2B1CC, timing=transfer, faulted=0, lateness_max=86, irq_lost=0, held=0
jp exact:     mdrt ntsc-j, 1920 frames, 22457459 insns, 245660686 cycles, 1772537 DMA B, ..., vdp=373BEA16, timing=exact, faulted=0
jp bulk:      mdrt ntsc-j, 1920 frames, 22447839 insns, 245660678 cycles, 1772537 DMA B, ..., vdp=373BEA16, timing=bulk, faulted=0, lateness_max=0
jp transfer:  mdrt ntsc-j, 1920 frames, 22447890 insns, 245660689 cycles, 1772537 DMA B, ..., vdp=373BEA16, timing=transfer, faulted=0, lateness_max=88, irq_lost=0, held=0
```

Before static test points, the transfer lines were:

```
usa transfer: mdrt ntsc-u, 2580 frames, 29934423 insns, 330144576 cycles, 2115513 DMA B, ..., vdp=0CC2B1CC, timing=transfer, faulted=0, lateness_max=422, irq_lost=0, held=0
jp transfer:  mdrt ntsc-j, 1920 frames, 22448953 insns, 245660677 cycles, 1774329 DMA B, ..., vdp=373BEA16, timing=transfer, faulted=0, lateness_max=424, irq_lost=0, held=0
```

`held=0` is expected in the interpreter build (see "Held steps").

## Result: distance from exact (Host)

Each table lists the pixel rows only where a checkpoint differs. The exact
column is the exact run on the same route.

### USA route, bulk

| Row | exact | bulk |
| --- | --- | --- |
| reference rate (delay / insn cycles) | 0.01516 | 0.01516 |
| mean rate (total delay / total insn cycles) | 0.01516 | 0.01562 |
| min / max frame rate | 0.01439 / 0.01563 | 0.01554 / 0.01564 |
| frames outside the speed limit (+-0.005) | 0 (not a limit) | 0 |
| first differing work RAM frame / count | - | 57 / 223 |
| insn cycles to frame 360 | 44709674 | 44692494 (-0.038%) |
| insn cycles to frame 1100 | 91910252 | 91869364 (-0.044%) |
| insn cycles to frame 1920 | 102280240 | 102231044 (-0.048%) |
| insn cycles to frame 2580 | 82430014 | 82391641 (-0.047%) |
| lag frames to frame 360 (of 360) | 114 | 114 |
| lag frames to frame 1100 (of 740) | 34 | 34 |
| lag frames to frame 1920 (of 820) | 53 | 53 |
| lag frames to frame 2580 (of 660) | 0 | 0 |
| pixels differing at the 31 checkpoints | - | 0 at all |
| lateness_max | - | 0 |
| faulted | 0 | 0 |

All limits pass.

### USA route, transfer

With static test points (limit 100). The last column is the run before
them, which failed the lateness limit.

| Row | exact | transfer | transfer before static points |
| --- | --- | --- | --- |
| reference rate (delay / insn cycles) | 0.01516 | 0.01516 | 0.01516 |
| mean rate (total delay / total insn cycles) | 0.01516 | 0.01562 | 0.01562 |
| min / max frame rate | 0.01439 / 0.01563 | 0.01554 / 0.01564 | 0.01554 / 0.01564 |
| frames outside the speed limit (+-0.005) | 0 (not a limit) | 0 | 0 |
| first differing work RAM frame / count | - | 57 / 438 | 57 / 438 |
| insn cycles to frame 360 | 44709674 | 44692677 (-0.038%) | 44692751 (-0.038%) |
| insn cycles to frame 1100 | 91910252 | 91869458 (-0.044%) | 91869635 (-0.044%) |
| insn cycles to frame 1920 | 102280240 | 102231060 (-0.048%) | 102231055 (-0.048%) |
| insn cycles to frame 2580 | 82430014 | 82391641 (-0.047%) | 82391630 (-0.047%) |
| lag frames to frame 360 (of 360) | 114 | 114 | 114 |
| lag frames to frame 1100 (of 740) | 34 | 34 | 34 |
| lag frames to frame 1920 (of 820) | 53 | 53 | 53 |
| lag frames to frame 2580 (of 660) | 0 | 0 | 0 |
| pixels differing at the 31 checkpoints | - | 0 at all | 0 at all |
| lateness_max | - | 86 | 422 |
| irq_lost | - | 0 | 0 |
| faulted | 0 | 0 | 0 |

All limits pass (before static points: `FAIL lateness: lateness_max 422
above 100`).

### Japan route, bulk

| Row | exact | bulk |
| --- | --- | --- |
| reference rate (delay / insn cycles) | 0.01516 | 0.01516 |
| mean rate (total delay / total insn cycles) | 0.01517 | 0.01562 |
| min / max frame rate | 0.01439 / 0.01563 | 0.01554 / 0.01564 |
| frames outside the speed limit (+-0.005) | 0 (not a limit) | 0 |
| first differing work RAM frame / count | - | 57 / 223 |
| insn cycles to frame 360 | 44682531 | 44666612 (-0.036%) |
| insn cycles to frame 1100 | 91910230 | 91869261 (-0.045%) |
| insn cycles to frame 1920 | 102280240 | 102231044 (-0.048%) |
| lag frames to frame 360 (of 360) | 115 | 115 |
| lag frames to frame 1100 (of 740) | 34 | 34 |
| lag frames to frame 1920 (of 820) | 53 | 53 |
| pixels differing at the 17 checkpoints | - | 0 at all |
| lateness_max | - | 0 |
| faulted | 0 | 0 |

All limits pass.

### Japan route, transfer

With static test points (limit 100), and the run before them.

| Row | exact | transfer | transfer before static points |
| --- | --- | --- | --- |
| reference rate (delay / insn cycles) | 0.01516 | 0.01516 | 0.01516 |
| mean rate (total delay / total insn cycles) | 0.01517 | 0.01562 | 0.01562 |
| min / max frame rate | 0.01439 / 0.01563 | 0.01554 / 0.01564 | 0.01554 / 0.01564 |
| frames outside the speed limit (+-0.005) | 0 (not a limit) | 0 | 0 |
| first differing work RAM frame / count | - | 57 / 437 | 57 / 744 |
| insn cycles to frame 360 | 44682531 | 44666928 (-0.035%) | 44677084 (-0.012%) |
| insn cycles to frame 1100 | 91910230 | 91869447 (-0.044%) | 91869571 (-0.044%) |
| insn cycles to frame 1920 | 102280240 | 102231053 (-0.048%) | 102231045 (-0.048%) |
| lag frames to frame 360 (of 360) | 115 | 115 | 114 |
| lag frames to frame 1100 (of 740) | 34 | 34 | 34 |
| lag frames to frame 1920 (of 820) | 53 | 53 | 53 |
| pixels differing at frame-000360.ppm | - | 0 of 71680 | 16595 of 71680 |
| pixels differing at the other 16 checkpoints | - | 0 at all | 0 at all |
| lateness_max | - | 88 | 424 |
| irq_lost | - | 0 | 0 |
| faulted | 0 | 0 | 0 |

All limits pass (before static points: `FAIL lateness: lateness_max 424
above 100`).

## Interpretation

| Limit | USA | Japan | Verdict |
| --- | --- | --- | --- |
| Speed (+-0.005 of 0.01516, every frame) | bulk and transfer: 0 frames outside | bulk and transfer: 0 frames outside | pass |
| Lateness (`lateness_max` at most 100, transfer) | 86 (422 before static test points) | 88 (424 before) | pass |
| Health (`faulted=0`; last window's lag frames below its frames) | pass | pass | pass |

All three limits pass on both routes since static test points were added.

- **Speed limit: passes (Confirmed for these two routes).** No frame of
  either relaxed mode is outside 0.005 of the reference rate 0.01516. The
  relaxed modes charge a steady 2/128 = 0.01563 per instruction cycle (frame
  rates 0.01554 to 0.01564); their mean is 0.00046 above the reference. The
  exact mode's own frame rates run from 0.01439 to 0.01563. The brief's
  retune of `M68K_BULK_PERIOD` was therefore not needed.
- **Health: passes.** `faulted=0` in all six runs. The last window's lag
  frames equal exact's on the USA route (0 of 660) and on Japan (53 of 820).
- **Lateness limit: passes with static test points (Confirmed for these two
  routes).** Transfer's `lateness_max` was 422 on the USA route and 424 on
  Japan, against a limit of 100. With the static test point table at its
  default limit of 100 worst-case cycles it is 86 and 88 (see "Static test
  points").
- **Instruction cycles:** every window is within 0.05% of exact, far
  inside the 3% mark.
- **Work RAM differs from exact** in both relaxed modes from frame 57: 223
  frames in bulk and 438 in transfer (USA); 223 and 437 (Japan; 744 before
  static test points). The checkpoint pixels match on both routes in both
  modes. Work RAM is not part of the limits; the cause is not investigated.
- **Japan, transfer, before static test points: a pixel difference.** The
  frame 360 checkpoint differed in 16,595 of 71,680 pixels (the next
  checkpoint, frame 372, matched), and the run's DMA total (1,774,329 B)
  differed from exact's and bulk's (1,772,537 B); the frame 360 lag count
  was 114 against 115. With static test points all three match exact. Why
  the late run ends changed this frame was not investigated (Unknown).

## Held steps in transfer mode (Host)

In transfer mode, when translated code leaves a run between test points,
the interpreter steps single instructions until the next test point. This
cost is counted in `held_insns_total` (`src/mdrt/m68k.h`), only for
instructions stepped after translated code has run in the same `m68k_run`
call. `run_mdrt` prints it as `held=`. It is meaningful only in the
translated build, so one transfer run of that build gave it
(`TIMING=transfer tools/mdrt/route_parity.sh --combat
local/mdrt/exp35/parity-transfer-t5`, translated runner `aot`, USA route,
`-DMDRT_IRQ_LOST`):

```
mdrt ntsc-u, 2580 frames, 29934423 insns, 330144576 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=transfer, faulted=0, lateness_max=24, irq_lost=0, held=1617
```

With static test points (`TIMING=transfer tools/mdrt/route_parity.sh --combat
local/mdrt/exp35/parity-transfer-5b`, at `6c801d0`):

```
mdrt ntsc-u, 2580 frames, 29934401 insns, 330144588 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=transfer, faulted=0, lateness_max=76, irq_lost=0, held=1466
```

- **Held steps: 1,466 over 2,580 frames, 0.57 per frame** (1,617, 0.63 per
  frame, before static test points). The path is cheap.
- **`lateness_max` in these lines is not complete** in the translated build
  (it hides the instruction boundaries); the interpreter's figure (86, 422
  before) is the one that counts.
- The parity script compares the two builds' summary lines without
  `lateness_max` and `held`. Exact mode prints neither.
  `route_parity.sh --combat` on exact and with `TIMING=transfer` both end in
  `PARITY OK`; exact still gives 29,947,588 insns and 330,144,588 cycles.

## Static test points (Host)

Evidence: host emulation, the two routes above; Confirmed for this ROM and
profile.

`python -m tools.m68k.test_points ROM --profile
saturn/port/sor1_aot_profile.txt [--limit N]` writes a C table
(`mdrt_test_points`, ascending, and `mdrt_test_point_count`) of 68000
addresses at which transfer mode also tests the budget, before the
instruction there runs. It walks every straight-line run from every entry
the translator knows (the profile's entries, the vectors, the kernel exits
and everything static discovery reaches from them, with the translator's
decoder), counting worst-case cycles from 0 at each entry and after each
test point instruction; an instruction is listed when the count is above 0
and adding it would pass the limit. The interpreter gets the table with
`m68k_set_test_points` and treats a listed PC as a test point while it holds
for one; translated transfer code calls the same Python function and tests
the budget before each listed instruction. Exact and bulk ignore the table.

- **Table:** 351 addresses at the default limit of 100 (1,404 bytes of
  table). 236 of them are inside translated code; the rest are in code the
  interpreter runs.
- **Translated transfer output:** 2,079 budget tests (1,793 before: 286
  static tests added, some instructions being emitted in two blocks);
  2,506,314 bytes (2,482,741 before), or 2,429,762 without the diagnostic
  `AOT_INSN_INDEX` calls (2,406,187 before). All 65 kernels are still
  emitted; exact and bulk output is byte-identical.
- **Measured `lateness_max`** (interpreter build) against the generation
  limit. The measure includes bus wait states and the bulk delay, which
  the walk does not count. A generation limit of 100 keeps it within the
  lateness limit, so no lower limit was needed; 110 would not.

| Generation limit | Addresses | USA | Japan |
| ---: | ---: | ---: | ---: |
| none | 0 | 422 | 424 |
| 90 | 411 | 80 | 80 |
| **100** (default) | 351 | **86** | **88** |
| 110 | 302 | 102 | 102 |
| 120 | 248 | 112 | 110 |

- **Parity:** `route_parity.sh --combat` gives `PARITY OK` in all three
  modes (`local/mdrt/exp35/parity-{exact,bulk,transfer}-5b`); exact still
  gives 29,947,588 insns and 330,144,588 cycles, bulk 29,934,375 and
  330,144,576.

## Mednafen's full cache mode against the console

Evidence: Saturn emulator and Saturn hardware. The figures below are
Confirmed for this image on this console, one run each. The general claim
that Mednafen's full mode predicts the console's time is only Supported.

The image is `SOR1-PROF` from [EXP-0034](../EXP-0034/README.md) (BIN SHA-256
`adc07fa972060d207f58d7e3d31d77b3cbdf19faa5402a0420f4a565b87d6aba`). It ran
in stock Mednafen 1.32.1, quiet profile, muted, with the added option
`-ss.dbg_cem full`. The log shows `CPU Cache Emulation Mode: Full`; raw
files are in `local/mdrt/exp35/raw/prof-cemfull.vSRvEu/`. The option came from
the source study in [EXP-0039](../EXP-0039/README.md). Figures are FRT/128
ticks per frame unless noted; the windows are boot, title, stage1, combat.

Command (RUN is a new folder holding a copy of
`local/mednafen/saturn-quiet/mednafen.cfg` and a link to its `firmware`, as
`tools/saturn/run_bench.sh` sets it up):

```
MEDNAFEN_HOME=RUN /opt/homebrew/bin/mednafen -force_module ss -sound 1 -sound.volume 0 -ss.region_autodetect 0 -ss.region_default na -video.glvsync 0 -video.blit_timesync 0 -ss.dbg_cem full -qtrecord RUN/capture.mov build/saturn-sor1-bench.eIXxsm/satiator/saturn-sor1-bench.cue
```

The emulator was stopped after 200 seconds and the last frame of the capture
was extracted with `ffmpeg`, exactly as that script does.

| | Console (EXP-0034) | Mednafen full | Mednafen default |
| --- | --- | --- | --- |
| Step/F | 1965, 2357, 2393, 2746 | 1925, 2306, 2338, 2682 | 1438, 1555, 1568, 1704 |
| Max | 10151, 9006, 11939, 6562 | 9917, 8799, 11616, 6343 | 6750, 6248, 7249, 4172 |
| Conv/F | 93, 127, 103, 160 | 81, 83, 72, 114 | 73, 73, 62, 102 |
| VB (frames 360, 740, 820, 660) | 359, 750, 828, 661 | 359, 744, 822, 660 | 359, 740, 820, 660 |
| FRAME, RUN, AOT (combat) | 2653, 2628, 2419 | 2592, 2568, 2367 | 1635, 1621, 1493 |
| IDLE, STEP, IRQ (combat) | 59, 93, 11 | 58, 90, 11 | 36, 56, 5 |
| VDPW, SOUND, SNDW (combat) | 147, 90, 38 | 143, 88, 36 | 122, 68, 30 |

The emulation was exact in full mode (`WRAM 20D29C91`, `INSNS 29947588`).

What the table shows, as full mode's difference from the console:
- **Step/F:** -2.0%, -2.2%, -2.3%, -2.3% (boot, title, stage1, combat).
- **Max:** -2.3%, -2.3%, -2.7%, -3.3%. The combat window is outside 3%.
- **Conv/F:** -12.9%, -34.6%, -30.1%, -28.7%. Video conversion is far
  below the console in every window.
- **Combat profile slots:** FRAME -2.3%, RUN -2.3%, AOT -2.1%, IDLE -1.7%,
  STEP -3.2%, IRQ 0.0%, VDPW -2.7%, SOUND -2.2%, SNDW -5.3%. Seven of the
  nine are within 3%; STEP (-3.2%) and SNDW (-5.3%) are not. The small slots
  are few ticks (SNDW is 38 against 36), so one tick is several percent.
- **VB:** full mode is nearer the console than default mode in the title and
  stage1 windows (744 and 822 against the console's 750 and 828; default
  740 and 820) but still 6 short of it in each.
- **Default mode** is 27-38% below the console on step time.

Consequence adopted for this experiment: every bench image is run in
Mednafen in both modes.

## Hardware cost image

The `HW-COST` image measures what the master SH-2 pays for code fetch,
data access and B-bus stores. Its results are in
[hwcost.md](hwcost.md). Headline: cold code costs about 7 cycles per 16-byte
line from High WRAM and 56 from Low WRAM in Mednafen's full mode, and nothing
in its default mode or in Emir. The second SH-2 was found running at boot
and the image stops it.

## Open

- Why work RAM differs from exact in the relaxed modes from frame 57
  (not a limit).
- Why the Japan transfer frame 360 checkpoint differed before static test
  points.

## Heavy route

The 5,400-frame route (`BENCH_HEAVY=1`), its check tables, images and
Mednafen figures in both cache modes are in [heavy.md](heavy.md).
