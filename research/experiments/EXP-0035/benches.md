# EXP-0035 — Relaxed-timing, `-Os` and slave-off bench images

PORT-001, 2026-11-26. Route benchmark images built from one tree, each run
in Mednafen twice, in its default cache mode and with `-ss.dbg_cem full`,
so that each change is scored before a console session.

## Setup

- **Tool revision.** Branch `exp-0035-console-card` at `70eeab3` (static
  test points for transfer timing), merged into this task's branch, plus
  this task's commits: the `TIMING` and `PORT_SSHOFF` build switches, the
  work RAM check tables, the one-line check report, `MEDNAFEN_ARGS`, and the
  compile-time timing mode (below).
- **Input.** `local/inputs/streets-of-rage-world.gen` (SHA-256
  `dd44f120…a95c0`). The route is the 2,580-frame USA combat route of
  `tools/mdrt/route_parity.sh --combat` (windows end at 360, 1100, 1920 and
  2580: boot, title, stage1, combat).
- **Build.** `saturn/port/build.sh` in the pinned Yaul 1.0.0 image.
- **Runs.** Stock Mednafen 1.32.1, quiet profile, muted, through
  `tools/saturn/run_bench.sh BUILD local/mdrt/exp35/raw LABEL` (90 seconds)
  for default mode, and
  `MEDNAFEN_ARGS='-ss.dbg_cem full' tools/saturn/run_bench.sh BUILD local/mdrt/exp35/raw LABEL 200`
  for full mode. Every full-mode `mednafen.log` shows
  `CPU Cache Emulation Mode: Full`; every default one shows `Data only`.
  Raw folders are `local/mdrt/exp35/raw/t6r2-*`.
- **Figures** are FRT/128 ticks per frame, read from each run's `report.png`.
  The profile slots cover the combat window. The calls column of the
  profile is partly covered by the game's last frame and is not recorded.
  Over is the frames over the 3,507-tick budget.

## Timing mode folded at compile time

Saturn builds pass `-DMDRT_TIMING=<0|1|2>` to every source. In `m68k.c`,
each read of the mode goes through `M68K_TIMING_OF(cpu)` (`m68k.h`), which
is that constant when `MDRT_TIMING` is defined and `cpu->timing` otherwise,
so the compiler drops the other modes' code. In such a build
`m68k_set_timing` faults the CPU when asked for any other mode, and
`main.c` still halts on a white screen when the translated code's mode
differs. Host builds define nothing and behave as before: `route_parity.sh
--combat` prints `PARITY OK` with exact `29947588 insns, 330144588 cycles`,
bulk `29934375 insns, 330144576 cycles` and transfer `29934401 insns,
330144588 cycles, lateness_max=86, irq_lost=0` (the interpreter's figures).
In the exact image's link map, `m68k_bulk_budget` (bulk only),
`m68k_set_irq_delayed` and `md_bus_sync_irq` are gone; with link-time
optimization the other relaxed-mode helpers were already inlined.

Before the mode was folded, the exact image (`BENCH_CHECK=1`, BIN
`967e3b92…02e08`, `.text` 752,032 bytes, High WRAM end `0x060F8000`, no room
left) showed in Mednafen Step/F 1477 / 1596 / 1604 / 1738 (default) and
2025 / 2413 / 2418 / 2767 (full); combat AOT 1512 / 2418; and in full mode
a run-loop overhead (RUN minus AOT, IDLE, STEP and IRQ) of 59 ticks against
`SOR1-PROF`'s 42. Its default-mode combat VDPW slot was 221 (the same in a
repeat run), against 120-123 in every other image. Raw:
`local/mdrt/exp35/raw/t6-exact-*`.

## Work RAM checks and transfer test points

The translated-code host runner, built as `route_parity.sh` builds it
(`-DMDRT_IRQ_LOST -DMDRT_ENABLE_AOT`, code from
`aot_recomp --max-insns 6000 --profile saturn/port/sor1_aot_profile.txt --timing MODE`,
and for transfer `-DMDRT_TEST_POINTS` with
`tools.m68k.test_points ROM --profile saturn/port/sor1_aot_profile.txt`,
351 points), ran the route with `--timing MODE --wram-trace TRACE`:

```
mdrt ntsc-u, 2580 frames, 29934375 insns, 330144576 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=bulk, faulted=0, lateness_max=0
mdrt ntsc-u, 2580 frames, 29934401 insns, 330144588 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=transfer, faulted=0, lateness_max=76, irq_lost=0, held=1466
```

`./invenv.sh python -m tools.saturn.bench_check TRACE > saturn/port/bench_check_<mode>.inc`
made 258 checks per mode. Traces (in `local/mdrt/exp35/t6/bulk/` and
`t6/transfer/`): bulk SHA-256 `c589d943…95f66`, transfer `93bf0f2b…72af6`.
The FNV-1a digest of each trace's last frame, as `bench_hash` computes it,
is `20D29C91` in both modes: the same final work RAM as exact.

`TIMING=transfer` makes `build.sh` write `test_points.c` into the build
folder with the ROM and profile the translator is given; the Makefile links
it and `main.c` calls `m68k_set_test_points` after `md_system_set_timing`.

## Images

Flags common to all: `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1`.

| Image | Added to the common flags | BIN SHA-256 | High WRAM end | `.text` |
| --- | --- | --- | --- | --- |
| `PROF-EQ` | (none: `SOR1-PROF`'s flags) | `a55d065883a7ca42d72d6aeb15f49dc00face23f7804bc4925eda23395effb54` | `0x060F7800` | 749,776 |
| exact | `BENCH_CHECK=1` | `c3f9cc096d8df233b2ff8aa301de09fd0d87767472f65d0f3e4076f677ee3e75` | `0x060F7800` | 749,936 |
| `SOR1-T1` | `BENCH_CHECK=1 TIMING=bulk` | `509a715b5821dbb1eafab391945cedc98746d5087cfd3529bad86d5a741d4d7d` | `0x060C7000` | 560,528 |
| `SOR1-T2` | `BENCH_CHECK=1 TIMING=transfer` | `2ed28871d0342d77d39696e920d98192d8e5e9ea14e3507fbfc67ebcee78fe6b` | `0x060C1EA0` | 537,920 |
| `SOR1-OS` | `AOT_OPT=Os` | `c330dc31475b70114c57aa69e05fcebf70eea78707332bec46b61164666ccc40` | `0x060E3EA0` | 669,312 |
| `SOR1-SSH` | `BENCH_CHECK=1 PORT_SSHOFF=1` | `6778f984faa63a9b7d290a9e7bdca4245b740c042067e6f6e22632fb616042df` | `0x060F7800` | 750,016 |

Each build command is `<flags> saturn/port/build.sh`. The exact image ends
2,048 bytes under the build script's limit (`0x060F8000`); folding the mode
saved 2,096 bytes of `.text`. `SOR1-PROF` (EXP-0034) had 742,768 bytes.

With `PORT_SSHOFF` unset, the image is byte-identical to the same tree
without the `PORT_SSHOFF` lines in `main.c` and the `Makefile` (checked
before the fold, BIN `967e3b92…02e08` both).

## Results

Every image ends with `WRAM 20D29C91`, `SOUND 5351 TRIES 1`, and its
mode's instruction count (`INSNS 29947588` exact, `29934375` bulk,
`29934401` transfer) in both modes; every `BENCH_CHECK` image shows
`CHK 258 OK` in both modes.

### Window tables

Columns: Step/F, Max, Conv/F, Video/F, Over, VB for the windows of 360, 740,
820 and 660 frames.

| Image, mode | 360 frames | 740 frames | 820 frames | 660 frames |
| --- | --- | --- | --- | --- |
| `PROF-EQ`, default (`lekz8r`) | 1455, 6898, 73, 2044, 10, 359 | 1578, 6303, 72, 1928, 19, 740 | 1592, 7192, 62, 1914, 19, 820 | 1735, 4246, 101, 1771, 5, 660 |
| `PROF-EQ`, full (`1Lh4H0`) | 1967, 10477, 81, 1529, 11, 359 | 2366, 9249, 82, 1171, 128, 747 | 2380, 11921, 71, 1136, 132, 823 | 2737, 6576, 114, 768, 111, 661 |
| exact, default (`MeNZxc`) | 1451, 6898, 74, 1935, 60, 360 | 1574, 6307, 72, 1816, 129, 740 | 1587, 7187, 62, 1803, 116, 820 | 1731, 4248, 101, 1659, 83, 660 |
| exact, full (`mxDjGd`) | 1965, 10440, 81, 1419, 12, 360 | 2360, 9226, 82, 1073, 130, 749 | 2375, 11936, 71, 1044, 138, 827 | 2726, 6563, 113, 662, 116, 659 |
| `SOR1-T1`, default (`OU4kut`) | 1425, 7781, 74, 1961, 40, 360 | 1572, 7529, 73, 1818, 70, 740 | 1542, 6820, 62, 1848, 99, 820 | 1677, 4245, 101, 1713, 80, 660 |
| `SOR1-T1`, full (`yA5j9b`) | 1969, 11065, 81, 1415, 8, 360 | 2321, 9018, 82, 1087, 101, 744 | 2292, 9981, 71, 1097, 108, 820 | 2596, 6343, 113, 794, 105, 660 |
| `SOR1-T2`, default (`ZHbKCD`) | 1351, 7688, 73, 2034, 9, 360 | 1516, 7391, 73, 1873, 17, 740 | 1494, 6856, 62, 1895, 17, 820 | 1633, 4200, 102, 1756, 8, 660 |
| `SOR1-T2`, full (`AAhrYy`) | 1861, 10863, 81, 1522, 9, 360 | 2223, 8768, 83, 1170, 57, 741 | 2211, 9936, 72, 1178, 82, 820 | 2495, 6158, 114, 894, 87, 660 |
| `SOR1-OS`, default (`AIkMXu`) | 1602, 8215, 73, 1896, 42, 359 | 1721, 8860, 73, 1785, 58, 740 | 1716, 8251, 62, 1790, 63, 820 | 1915, 4824, 102, 1591, 52, 660 |
| `SOR1-OS`, full (`iItj4e`) | 2101, 11191, 80, 1394, 18, 359 | 2484, 10868, 82, 1092, 138, 756 | 2468, 13005, 72, 1078, 162, 829 | 2849, 6899, 114, 659, 130, 661 |
| `SOR1-SSH`, default (`3VWrp7`) | 1420, 6742, 73, 1968, 59, 360 | 1536, 6207, 71, 1856, 120, 740 | 1547, 7078, 61, 1844, 135, 820 | 1687, 4141, 99, 1705, 105, 660 |
| `SOR1-SSH`, full (`8XWiKm`) | 1776, 9416, 78, 1611, 10, 360 | 2105, 8284, 77, 1286, 52, 740 | 2120, 10763, 67, 1270, 81, 820 | 2426, 5839, 105, 964, 75, 660 |

The run folder is `local/mdrt/exp35/raw/t6r2-<image>-<mode>.<suffix>`.

### Profile slots (combat window, ticks per frame)

| Image, mode | FRAME | RUN | AOT | IDLE | STEP | IRQ | VDPW | SOUND | SNDW |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `PROF-EQ`, default | 1666 | 1653 | 1519 | 39 | 61 | 5 | 122 | 66 | 30 |
| `PROF-EQ`, full | 2651 | 2626 | 2409 | 62 | 99 | 11 | 146 | 83 | 41 |
| exact, default | 1663 | 1649 | 1515 | 39 | 60 | 5 | 122 | 66 | 29 |
| exact, full | 2639 | 2614 | 2399 | 62 | 98 | 10 | 146 | 84 | 38 |
| `SOR1-T1`, default | 1607 | 1594 | 1455 | 30 | 58 | 5 | 121 | 67 | 30 |
| `SOR1-T1`, full | 2509 | 2485 | 2254 | 50 | 98 | 10 | 146 | 84 | 37 |
| `SOR1-T2`, default | 1563 | 1549 | 1422 | 27 | 51 | 5 | 121 | 67 | 29 |
| `SOR1-T2`, full | 2409 | 2382 | 2158 | 47 | 87 | 11 | 149 | 83 | 37 |
| `SOR1-OS`, default | 1846 | 1833 | 1699 | 39 | 60 | 5 | 122 | 66 | 30 |
| `SOR1-OS`, full | 2764 | 2739 | 2522 | 61 | 100 | 11 | 143 | 81 | 36 |
| `SOR1-SSH`, default | 1621 | 1607 | 1478 | 37 | 58 | 4 | 118 | 64 | 29 |
| `SOR1-SSH`, full | 2348 | 2328 | 2140 | 53 | 87 | 8 | 132 | 76 | 35 |

### `PROF-EQ` against `SOR1-PROF`

`SOR1-PROF`'s Mednafen figures are in the EXP-0035 README.

| | Default | Full |
| --- | --- | --- |
| Step/F | +1.2%, +1.5%, +1.5%, +1.8% | +2.2%, +2.6%, +1.8%, +2.1% |
| FRAME | 1666 / 1635 (+1.9%) | 2651 / 2592 (+2.3%) |
| RUN | 1653 / 1621 (+2.0%) | 2626 / 2568 (+2.3%) |
| AOT | 1519 / 1493 (+1.7%) | 2409 / 2367 (+1.8%) |
| IDLE | 39 / 36 (+8.3%) | 62 / 58 (+6.9%) |
| STEP | 61 / 56 (+8.9%) | 99 / 90 (+10.0%) |
| IRQ | 5 / 5 (0) | 11 / 11 (0) |
| VDPW | 122 / 122 (0) | 146 / 143 (+2.1%) |
| SOUND | 66 / 68 (-2.9%) | 83 / 88 (-5.7%) |
| SNDW | 30 / 30 (0) | 41 / 36 (+13.9%) |

VB: default 359, 740, 820, 660 (`SOR1-PROF` the same); full 359, 747, 823,
661 (`SOR1-PROF` 359, 744, 822, 660). Full-mode run-loop overhead (RUN minus
AOT, IDLE, STEP and IRQ) is 45 against 42.

### Comparison (combat window)

Change from the exact image in the same Mednafen mode.

| Image | Step/F default | AOT default | Step/F full | AOT full |
| --- | --- | --- | --- | --- |
| exact | 1731 | 1515 | 2726 | 2399 |
| `PROF-EQ` | 1735 (+0.2%) | 1519 (+0.3%) | 2737 (+0.4%) | 2409 (+0.4%) |
| `SOR1-T1` | 1677 (-3.1%) | 1455 (-4.0%) | 2596 (-4.8%) | 2254 (-6.0%) |
| `SOR1-T2` | 1633 (-5.7%) | 1422 (-6.1%) | 2495 (-8.5%) | 2158 (-10.0%) |
| `SOR1-OS` | 1915 (+10.6%) | 1699 (+12.1%) | 2849 (+4.5%) | 2522 (+5.1%) |
| `SOR1-SSH` | 1687 (-2.5%) | 1478 (-2.4%) | 2426 (-11.0%) | 2140 (-10.8%) |

For reference, the console's figures for `SOR1-PROF` (EXP-0034): Step/F
1965 / 2357 / 2393 / 2746, AOT 2419.

## Interpretation

Evidence: Saturn emulator (Mednafen 1.32.1), one run per image and mode.
Each figure is Confirmed for the image and mode named. What the console
will show for these images is a Hypothesis.

- **The images run the route correctly.** All six end with the expected
  work RAM digest and instruction count in both modes, and the five
  `BENCH_CHECK` images pass all 258 checks. Confirmed (Saturn emulator).
- **Folding the mode removed most of the regression.** Against the image
  built before the fold, exact's combat Step/F fell 0.4% (default) and 1.5%
  (full), its full-mode run-loop overhead from 59 to 45 ticks, and its
  `.text` by 2,096 bytes. Confirmed for these images.
- **`PROF-EQ` is still 1-3% slower than `SOR1-PROF`.** Step/F is within 2%
  in default mode in every window and 1.8-2.6% above in full mode. In full
  mode FRAME, RUN, VDPW (all +2.1 to +2.3%) and the small IDLE, STEP, SOUND
  and SNDW slots are more than 2% off; AOT (+1.8%) is within. The generated
  C (`aot_gen.c`) is the same as `SOR1-PROF`'s apart from the mode check,
  and `m68k_aot.h` is unchanged for exact mode, yet the image's `.text` is
  7,008 bytes larger. A likely cause is the fields added to `m68k_t` after
  `refresh_at` (the timing and transfer-mode state), which move every later
  field (bus pointers, `aot_*` state, `io_*` counters) to larger offsets, so
  more of the SH-2's accesses to them need longer address sequences in the
  translated code and the interpreter. Hypothesis, not tested here.
- **The exact image's default-mode VDPW slot is no longer an outlier:** it
  is 122, as in `PROF-EQ` and `SOR1-PROF`, against 221 before the fold.
  Its cause was not found; code placement remains the Hypothesis.
- **Transfer timing is the largest timing gain:** combat Step/F -5.7%
  (default) and -8.5% (full), AOT -10.0% in full mode, with the smallest
  code (`.text` 28% below exact). Bulk gives about half of that (-3.1% and
  -4.8%). Supported.
- **Stopping the slave SH-2 is the largest single gain in full mode:**
  combat Step/F -11.0% and AOT -10.8%, and Step/F -9.6% to -11.0% in every
  window, against -2.5% in default mode. Supported (Saturn emulator);
  whether the console's master gains as much is a Hypothesis, the open
  question of [hwcost.md](hwcost.md).
- **`-Os` is slower in both modes:** +10.6% default and +4.5% full on
  combat Step/F, although its `.text` is 11% smaller. Supported.
