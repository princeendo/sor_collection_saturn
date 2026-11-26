# EXP-0035 — Relaxed-timing, `-Os` and slave-off bench images (stage 1)

PORT-001, 2026-11-26. Route benchmark images built from one tree and each
run in Mednafen twice, in its default cache mode and with `-ss.dbg_cem full`,
so that each change is scored before a console session. The transfer-timing
image (`SOR1-T2`) is left to a later stage.

## Setup

- **Tool revision.** Branch `exp-0035-console-card` at `7e3f807`, plus the
  commit that adds this file (the `TIMING` and `PORT_SSHOFF` switches, the
  bulk work RAM checks, the one-line check report and `MEDNAFEN_ARGS`).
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
  Raw folders are `local/mdrt/exp35/raw/t6-*`.
- **Figures** are FRT/128 ticks per frame, read from each run's `report.png`.
  The profile slots cover the combat window. The calls column of the
  profile is partly covered by the game's last frame and is not recorded.
  OVER is the frames over the 3,507-tick budget.

## Bulk work RAM checks

The translated-code host runner, built as `route_parity.sh` builds it
(`-DMDRT_IRQ_LOST -DMDRT_ENABLE_AOT`, code from
`aot_recomp --max-insns 6000 --profile saturn/port/sor1_aot_profile.txt --timing bulk`),
ran the route with `--timing bulk --wram-trace`:

```
mdrt ntsc-u, 2580 frames, 29934375 insns, 330144576 cycles, 2115513 DMA B, zram_r=7452 zram_w=31752 ym_w=25466 psg_w=760, vdp=0CC2B1CC, timing=bulk, faulted=0, lateness_max=0
```

This matches the bulk host reference. The trace (SHA-256 `c589d943…95f66`,
in `local/mdrt/exp35/t6/bulk/`) gave
`./invenv.sh python -m tools.saturn.bench_check TRACE > saturn/port/bench_check_bulk.inc`
(258 checks). The FNV-1a digest of the trace's last frame, as `bench_hash`
computes it, is `20D29C91`: the same final work RAM as exact.

## Images

| Image | Build command | BIN SHA-256 | High WRAM end | `.text` |
| --- | --- | --- | --- | --- |
| exact | `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1 BENCH_CHECK=1 saturn/port/build.sh` | `967e3b928435ff71b886daaeea3b28e2173ff0dceec4a1f8bfd35d4100d02e08` | `0x060F8000` | 752,032 |
| `SOR1-T1` | `TIMING=bulk` + the exact flags | `0d23bb0b170866f12f59430a1a3e30d49e4f7be1a682a9e16b5f6aeafcc16186` | `0x060C7800` | 561,504 |
| `SOR1-OS` | `AOT_OPT=Os PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1 saturn/port/build.sh` (no `BENCH_CHECK`) | `7e68d594bf28361b391b906c94c1156bfefd6ed17e487127cac3a128b73a51e3` | `0x060E46A0` | 671,392 |
| `SOR1-SSH` | `PORT_SSHOFF=1` + the exact flags | `0df0fa5951fc6589b4cfc7ea3710e42f09d076712743b7adbd3f36ceab83ae68` | `0x060F8000` | 752,080 |

The exact image ends exactly at the build script's limit (`0x060F8000`,
32 KiB below the end of High WRAM); it passes the check, with no room left.
The bulk image's `.text` is 25% smaller and the `-Os` image's 11% smaller.

With `PORT_SSHOFF` unset, the image is byte-identical to the same tree with
the `PORT_SSHOFF` lines removed from `main.c` and the `Makefile` (both BINs
`967e3b92…02e08`).

## Results

### exact

Default (`t6-exact-default.0MlI4b`; a repeat, `t6-exact-default-r2.aS4ORI`,
showed the same figures throughout):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1477 | 6960 | 73 | 1908 | 76 | 360 |
| 740 | 1596 | 6358 | 72 | 1794 | 149 | 740 |
| 820 | 1604 | 7194 | 62 | 1786 | 187 | 820 |
| 660 | 1738 | 4260 | 101 | 1652 | 160 | 660 |

Full (`t6-exact-full.f2V3px`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 2025 | 10549 | 81 | 1360 | 15 | 360 |
| 740 | 2413 | 9253 | 82 | 1034 | 135 | 752 |
| 820 | 2418 | 12022 | 71 | 1005 | 146 | 828 |
| 660 | 2767 | 6610 | 113 | 626 | 123 | 660 |

Both: `WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1`, `CHK 258 OK`.

### `SOR1-T1` (bulk timing)

Default (`t6-t1-default.fwg50r`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1453 | 7854 | 73 | 1932 | 9 | 360 |
| 740 | 1599 | 7564 | 72 | 1791 | 23 | 740 |
| 820 | 1563 | 6834 | 61 | 1827 | 24 | 820 |
| 660 | 1694 | 4257 | 101 | 1695 | 11 | 660 |

Full (`t6-t1-full.kwvXYV`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1996 | 11328 | 80 | 1387 | 10 | 360 |
| 740 | 2359 | 9313 | 82 | 1058 | 139 | 746 |
| 820 | 2310 | 9935 | 71 | 1074 | 109 | 819 |
| 660 | 2615 | 6427 | 114 | 775 | 104 | 660 |

Both: `WRAM 20D29C91 INSNS 29934375` (the bulk host run's digest and count),
`SOUND 5351 TRIES 1`, `CHK 258 OK`.

### `SOR1-OS` (`-Os` translated code, exact timing)

Default (`t6-os-default.vcFhc1`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1629 | 8271 | 73 | 1870 | 110 | 359 |
| 740 | 1745 | 8928 | 72 | 1761 | 225 | 740 |
| 820 | 1734 | 8225 | 62 | 1773 | 265 | 820 |
| 660 | 1928 | 4858 | 101 | 1578 | 218 | 660 |

Full (`t6-os-full.90Dg9j`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 2169 | 11550 | 81 | 1327 | 19 | 359 |
| 740 | 2554 | 11323 | 82 | 1032 | 140 | 758 |
| 820 | 2511 | 13145 | 72 | 1039 | 163 | 830 |
| 660 | 2887 | 7028 | 113 | 617 | 132 | 660 |

Both: `WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1` (no check line:
built without `BENCH_CHECK`).

### `SOR1-SSH` (exact, slave SH-2 stopped)

Default (`t6-ssh-default.spmQAW`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1445 | 6803 | 73 | 1943 | 84 | 360 |
| 740 | 1557 | 6256 | 71 | 1835 | 176 | 740 |
| 820 | 1564 | 7080 | 60 | 1828 | 206 | 820 |
| 660 | 1695 | 4155 | 99 | 1696 | 155 | 660 |

Full (`t6-ssh-full.8nyrya`):

| Frames | Step/F | Max | Conv/F | Video/F | Over | VB |
| --- | --- | --- | --- | --- | --- | --- |
| 360 | 1829 | 9500 | 77 | 1558 | 8 | 360 |
| 740 | 2151 | 8303 | 77 | 1249 | 83 | 742 |
| 820 | 2160 | 10794 | 67 | 1231 | 86 | 820 |
| 660 | 2465 | 5889 | 106 | 926 | 82 | 660 |

Both: `WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1`, `CHK 258 OK`.

### Profile slots (combat window, ticks per frame)

| Image, mode | FRAME | RUN | AOT | IDLE | STEP | IRQ | VDPW | SOUND | SNDW |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| exact, default | 1671 | 1657 | 1512 | 39 | 64 | 5 | 221 | 66 | 29 |
| exact, full | 2680 | 2655 | 2418 | 63 | 104 | 11 | 146 | 84 | 37 |
| `SOR1-T1`, default | 1625 | 1611 | 1466 | 31 | 61 | 5 | 123 | 68 | 29 |
| `SOR1-T1`, full | 2528 | 2504 | 2262 | 51 | 103 | 10 | 146 | 84 | 37 |
| `SOR1-OS`, default | 1860 | 1847 | 1703 | 39 | 63 | 5 | 122 | 66 | 30 |
| `SOR1-OS`, full | 2803 | 2779 | 2537 | 63 | 106 | 11 | 144 | 82 | 37 |
| `SOR1-SSH`, default | 1630 | 1617 | 1478 | 38 | 61 | 5 | 120 | 64 | 29 |
| `SOR1-SSH`, full | 2382 | 2360 | 2155 | 54 | 91 | 8 | 132 | 80 | 34 |

### Comparison (combat window)

Change from the exact image in the same Mednafen mode.

| Image | Step/F default | AOT default | Step/F full | AOT full |
| --- | --- | --- | --- | --- |
| exact | 1738 | 1512 | 2767 | 2418 |
| `SOR1-T1` | 1694 (-2.5%) | 1466 (-3.0%) | 2615 (-5.5%) | 2262 (-6.5%) |
| `SOR1-OS` | 1928 (+10.9%) | 1703 (+12.6%) | 2887 (+4.3%) | 2537 (+4.9%) |
| `SOR1-SSH` | 1695 (-2.5%) | 1478 (-2.2%) | 2465 (-10.9%) | 2155 (-10.9%) |

For reference, the console's figures for `SOR1-PROF` (EXP-0034, exact,
built before this branch's runtime changes): Step/F 1965 / 2357 / 2393 /
2746, AOT 2419.

## Interpretation

Evidence: Saturn emulator (Mednafen 1.32.1), one run per image and mode
(the exact default run was repeated and gave the same figures). Each figure
is Confirmed for the image and mode named. What the console will show for
these images is a Hypothesis.

- **The images run the route correctly.** All four end with the expected
  work RAM digest and instruction count, in both modes; the three
  `BENCH_CHECK` images pass all 258 checks. Confirmed (Saturn emulator).
- **The exact image is slower than `SOR1-PROF` in Mednafen.** Against
  `SOR1-PROF`'s figures, Step/F is +2.7%, +2.6%, +2.3%, +2.0% in default
  mode and +5.2%, +4.6%, +3.4%, +3.2% in full mode. The emulated work is
  the same (same digest and count), so the difference is the code: this
  branch's runtime changes, and where they put the code. Its full-mode
  combat figures (Step/F 2767, AOT 2418) are close to the console's figures
  for `SOR1-PROF` (2746, 2419), but that is a different image. Supported.
- **The exact image's default-mode VDPW slot is an outlier.** It is 221
  ticks per frame in the combat window (the same in the repeat run), against
  120-123 in the other three images, and 122 for `SOR1-PROF` (EXP-0035
  README). `SOR1-T1` and `SOR1-OS` keep the slave running, so the slave does
  not explain it; the cause is Unknown (code placement is a Hypothesis).
  It accounts for about 100 of exact's ticks per combat frame in default
  mode, so the default-mode percentages below are partly measured against
  this outlier. In full mode the exact image's VDPW (146) matches
  `SOR1-T1`'s.
- **`SOR1-SSH` in default mode** is within 0.5% of `SOR1-PROF`'s Step/F in
  every window. How much of its -2.5% against exact comes from the slave
  and how much from the VDPW outlier above cannot be separated with these
  runs. (The hardware cost image found the running slave slowed some
  default-mode rows too, see [hwcost.md](hwcost.md).)
- **Stopping the slave SH-2 is the largest gain in full mode:** combat
  Step/F and AOT both -10.9%, and Step/F -9.7% to -10.9% in every window
  (its `.text` is 48 bytes larger than exact's).
  Supported (Saturn emulator); whether the console's master gains as much is
  a Hypothesis, the open question of [hwcost.md](hwcost.md).
- **Bulk timing helps by about 2.5-6.5%:** -2.5% Step/F in default mode,
  -5.5% in full mode. Its code is 25% smaller, which full mode rewards more.
  Supported.
- **`-Os` is slower in both modes:** +10.9% default and +4.3% full on combat
  Step/F, although its `.text` is 11% smaller. Smaller code does not make up
  for the slower code `-Os` makes here. Supported.
