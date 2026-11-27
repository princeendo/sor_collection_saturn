# EXP-0035 — Sampling profiler (`SOR1-SAMP`)

PORT-001, 2026-11-26. This section belongs in the EXP-0035 record. It adds a
statistical profiler to the route benchmark and runs it in Mednafen in both
cache modes. The aim is to see which translated regions and runtime
functions take the master SH-2's time, so that a console run can be compared
with Mednafen region by region.

## What the image does

- **Switch.** `BENCH_SAMPLE=1` (`build.sh`, `Makefile`: `-DBENCH_SAMPLE`,
  `sampler.c`). It replaces the `MDRT_PROFILE` report and cannot be combined
  with `MDRT_PROFILE` or `BENCH_DUMP` (`#error`). With the switch off, the
  image is byte-identical to the image built before this change (below).
- **Window.** Sampling starts when the last window (combat, frames
  1921–2580) starts, where the profile slots are reset, and stops after the
  route.
- **Timer.** The master SH-2's FRT output compare A interrupts every 37
  FRT/128 ticks (4,736 cycles). The next compare is set from the counter at
  each sample, so a sample held off by masked interrupts is taken late, not
  lost. The handler never writes the counter, and it leaves clear-on-match
  off.
- **Priority.** Level 13, written to IPRB bits 8–11.
  - It is below VBlank-in (15) and VBlank-out (14), so the VBlank counts and
    the pacing are unaffected.
  - It is above the SCU's other sources (SMPC 8, DMA 5–6, sprite end 2), so
    samples taken during those handlers count where those handlers run.
  - A sample that falls during a VBlank handler is taken when the handler
    returns, so it counts against the code the handler interrupted.
  - `cpu_frt_init` sets the FRT level to 15. The SDK's
    `cpu_frt_interrupt_priority_set` clears only bit 11 and cannot lower it,
    so the level is written to IPRB directly.
- **Vector.** `cpu_intc_ihr_set(CPU_INTC_INTERRUPT_FRT_OCI, sampler_isr)`
  installs the handler (BIOS service `0x06000310`, vector `0x65` from VCRC).
  The BIOS writes the vector straight into the table, as it does for Yaul's
  own `__frt_oci_handler`. The handler therefore starts with the exception
  frame on the stack: the interrupted PC, then SR. The SCU's BIOS dispatch
  table and `scu_ihr_guard` are not involved.
- **Display wait.** In a paced benchmark about half of each frame in default
  mode is spent waiting for the display.
  - LTO inlines that wait into `_main`, so a sample's address alone does not
    separate it from work.
  - `saturn_video.c` sets the byte `sampler_waiting` around its two waits:
    `vdp2_sync_wait` in `saturn_video_wait`, which is the wait in
    `pace_present`, and `vdp1_sync_wait` in `saturn_video_present`.
  - The frame loop has no other place where it only waits.
  - A sample taken while the flag is set goes to a WAIT bucket, whatever its
    address.
  - `io_wait_sample`, the short spin between SCSP accesses, is sound work and
    is not marked.
- **Handler.** Assembly in `saturn/port/sampler.c`. Each step:
  1. It saves r0–r3. It does not multiply and calls nothing.
  2. It raises its own interrupt mask to 15; `rte` restores the mask.
  3. If `sampler_waiting` is set, it takes the WAIT bucket.
  4. Otherwise it masks the top three bits of the PC and takes a 64-byte
     bucket of `0x06004000`–`0x060FFFFF`, or the OTHER bucket for a PC
     outside that range.
  5. It adds one to the bucket. The buckets are saturating 16-bit words at
     Low WRAM `0x00220000`, accessed through the cache-through address
     `0x20220000`.
  6. It adds one to the 32-bit count in High WRAM (`_sampler_samples`; the
     flag is the byte after it).
  7. It writes OCRA as FRC + 37 and clears OCFA.
  8. It keeps the FRT byte latch (TEMP). It reads FRCL first, which returns
     the latch, and writes the latch back through OCRAH last. Code that the
     interrupt caught between its FRCH and FRCL reads therefore still reads
     the right counter value.

  The work path is 61 instructions, 2 more than before the WAIT bucket (the
  byte test costs four, and two came out of the saturation test and the
  count). The wait path skips the address arithmetic and is 50 instructions.
- **Map.** `tools/saturn/sample_map.py` writes the function map
  (`sampler_map.inc`) from `sh2eb-elf-nm -n` of the image. The table has 512
  entries, one per run of symbols with the same class and region id. This
  image needs 466; the transfer image needs 470.

  | Class | Screen | Symbols |
  | --- | --- | --- |
  | 0 region | `R` | `rgn_<id>` |
  | 1 interpreter | `I` | `exec_*`, `m68k_*`, and the static functions of `m68k.c` (`ea_resolve`, `take_irq`, …) |
  | 2 bus and VDP | `B` | `md_*`, and the `vdp_*` helpers of `md_vdp.c` |
  | 3 video | `V` | `saturn_video_*`, the static functions of `saturn_video.c`, the SDK's `vdp1_*`/`vdp2_*` |
  | 4 sound | `S` | `saturn_sound_*`, `ym_scsp_*`, `md_dac_*` (the DAC model), and the static functions of `saturn_sound.c`, `ym_scsp.c` and `md_dac.c` (`sound_write`, `dac_entry`, `seq_push`, …) |
  | 5 translated-code helpers | `A` | `aot_*`, the out-of-line helpers of `m68k_aot.h`, including the YM access helpers `aot_ym_*` |
  | 6 main | `M` | `main`: the frame loop and everything LTO inlined into it |
  | 7 library | `L` | libgcc's shift, division and block-move helpers (`__ashlsi3_r0`, `__udivdi3`, …), `memset`, `memcpy` |
  | 8 other | `O` | everything else in the image |

  Names are matched without leading underscores or LTO suffixes
  (`.lto_priv.0`, `.constprop.0`, …).
  - `saturn_sound_frame` itself has no symbol: LTO inlined it into `_main`,
    so its own code counts as main.
  - The functions it calls keep their names and count as sound.
- **Two-pass build** (inside the SDK container, `python3` 3.10):
  1. Link with a map of padding entries.
  2. Run `sample_map.py inc` on the first link's symbols.
  3. Delete `sampler.o` and link again.
  4. Run `sample_map.py check` on the second link's symbols. The build fails
     on a mismatch.

  The report reads the table through an empty `asm`, so LTO compiles the same
  code in both links.
- **Screen.** The sampler block replaces the profile block; the window table
  stays. It shows:
  - `SAMPLES <count> OTHER <bucket> WAIT <bucket>`;
  - the class totals on two lines, `R I B V S` and `A M L O`;
  - the 14 regions with the most samples, in two columns;
  - the usual `WRAM`/`INSNS`, `SOUND` and `CHK` lines.

  The class totals, OTHER and WAIT add up to SAMPLES.
  - Each bucket counts for the function that holds its first byte.
  - The final frame's sprites are hidden (VDP2 sprite priority 0), so the
    right column can be read.

## Setup

- **Tree.** Branch `exp-0035-console-card` at `9e5b2b9` plus this change.
- **Input.** `local/inputs/streets-of-rage-world.gen` (SHA-256
  `dd44f120…a95c0`).
- **Build.** Pinned Yaul 1.0.0 image.
- **Emulator.** Stock Mednafen 1.32.1 with the quiet profile, muted, through
  `tools/saturn/run_bench.sh`.
  - Default mode runs 90 s. Its log shows
    `CPU Cache Emulation Mode: Data only`.
  - Full mode uses `MEDNAFEN_ARGS='-ss.dbg_cem full'` and runs 200 s. Its log
    shows `CPU Cache Emulation Mode: Full`.
- **Histogram checks.** The sampler runs also pass `-autosave 1`, so Mednafen
  saves an exit state. The whole histogram was read from that state on the
  host (`local/mdrt/exp35/t7/hist_from_state.py`) and classified with the
  same map (`report_from_hist.py`, `by_function.py`). The host's SAMPLES,
  OTHER, WAIT, class totals and top regions equal the screens exactly in both
  modes.
- **Raw data.** `local/mdrt/exp35/raw/t7-*`.

| Image | Build command | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | --- | ---: | --- |
| `SOR1-SAMP` | `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_SAMPLE=1 saturn/port/build.sh` | `e6aa8790227e3cf53a8fe6f17543cae0f78b5e69b04a5cc540b5ec0637fc65bc` | 744,128 | `0x060F7080` |
| reference (switch off) | `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 saturn/port/build.sh` | `54cef48323d6424fc5420815d81cbab2e942553cb2748ec0c81b04f0ee7a8284` | 743,072 | `0x060F6080` |
| `SOR1-SAMP` transfer | `TIMING=transfer` and the `SOR1-SAMP` flags | `a99be4578a743687885e0b687cbce2e87caf8fe596df5c498c8ad62a6d911d04` | 534,208 | `0x060C1EA0` |

- **Room left.** `SOR1-SAMP` ends 3,968 bytes under the limit (`0x060F8000`).
- **Switch off.** The reference was built from `27964ea`, before any change
  of this task, and again from the final tree with `BENCH_SAMPLE` unset. The
  two builds have byte-identical BINs and ELFs.
- **Why the reference was run.** No current figure existed for an exact image
  built without the profile slots, so the reference image was run in both
  modes.

## Screens

Window columns: Step/F, Max, Conv/F, Video/F, Over, VB.

| Image, mode (raw) | 360 frames | 740 frames | 820 frames | 660 frames |
| --- | --- | --- | --- | --- |
| reference, default (`t7-base-default.ziWguc`) | 1369, 6364, 73, 2016, 7, 360 | 1490, 6090, 73, 1900, 25, 740 | 1513, 7196, 62, 1877, 27, 820 | 1665, 4034, 102, 1725, 10, 660 |
| reference, full (`t7-base-full.nbhYbi`) | 1819, 9595, 81, 1564, 9, 360 | 2220, 8469, 83, 1202, 120, 747 | 2254, 11528, 73, 1144, 110, 822 | 2626, 6169, 114, 757, 113, 659 |
| `SOR1-SAMP`, default (`t7-samp4-default.lgPHEi`) | 1368, 6353, 73, 2018, 23, 360 | 1488, 6090, 73, 1902, 63, 740 | 1509, 7164, 62, 1880, 57, 820 | 1725, 4195, 105, 1659, 41, 660 |
| `SOR1-SAMP`, full (`t7-samp4-full.l4Sm6x`) | 1830, 9467, 80, 1554, 11, 360 | 2230, 8374, 83, 1192, 120, 747 | 2255, 11502, 73, 1138, 109, 821 | 2781, 6624, 119, 606, 131, 660 |

The reference screens end with `INSNS 29947588`, `CYCLES 330144588`,
`WRAM 20D29C91 DONE`, `VDP2 MAPS 61F5428E`, `SOUND 5351 TRIES 1`,
`CHECKS 258` and `ALL OK`.

`SOR1-SAMP`, default mode:

```
SAMPLES 62469 OTHER 95 WAIT 27276
R12322 I4100 B2977 V1714 S931
A8232 M3071 L1559 O192
R10   2989     R89    283
R18   1479     R23    253
R19   1415     R3     219
R26   1307     R11    201
R56    613     R13    179
R16    471     R22    150
R21    357     R32    141
WRAM 20D29C91 INSNS 29947588
SOUND 5351 TRIES 1
CHK 258 OK
```

`SOR1-SAMP`, full mode:

```
SAMPLES 61306 OTHER 80 WAIT 8278
R23350 I5612 B3987 V1902 S1156
A11087 M3437 L1766 O651
R10   5544     R23    502
R18   3242     R89    496
R19   2842     R13    403
R26   2449     R11    358
R56   1162     R32    310
R21    786     R34    271
R16    503     R22    240
WRAM 20D29C91 INSNS 29947588
SOUND 5351 TRIES 1
CHK 258 OK
```

The class totals, OTHER and WAIT add up to SAMPLES in both modes:

- default: 12,322 + 4,100 + 2,977 + 1,714 + 931 + 8,232 + 3,071 + 1,559 +
  192 + 95 + 27,276 = 62,469;
- full: 23,350 + 5,612 + 3,987 + 1,902 + 1,156 + 11,087 + 3,437 + 1,766 +
  651 + 80 + 8,278 = 61,306.

In both modes the 32-bit count equals the bucket sum, so no bucket saturated.

`SOR1-SAMP` transfer, default mode only (`t7-samp4-transfer-default.MlvqYf`):

- Windows (Step/F, Max, Conv/F, Video/F, Over, VB): 1286, 7312, 73, 2100,
  12, 360 | 1447, 7216, 73, 1942, 22, 740 | 1436, 6672, 62, 1953, 22, 820 |
  1639, 4186, 105, 1744, 79, 660.
- Sampler: `SAMPLES 62471 OTHER 107 WAIT 28827`; `R10138 I3543 B4311 V1744
  S825`; `A8213 M2989 L1486 O288`.
- Top regions: R10 2665, R19 1242, R18 1228, R26 987, R56 533, R16 290, R21
  283 | R11 227, R89 184, R13 183, R23 130, R34 112, R32 102, R22 101.
- End lines: `WRAM 20D29C91 INSNS 29934401`, `SOUND 5351 TRIES 1`,
  `CHK 258 OK`. These are the transfer bench's expected values
  (`benches.md`).

## Results

### Correctness

- **The emulation is unchanged.** Both modes end with `WRAM 20D29C91`,
  `INSNS 29947588` and `CHK 258 OK`. The transfer variant ends with its own
  expected values.
- **The sample count matches the prediction.** SAMPLES is between 55,000 and
  70,000 in every run; 660 × 3,507 ÷ 37 ≈ 62,556. In full mode the count is
  2% lower, because samples are more often taken late.

Confirmed (Saturn emulator).

### Cost

The image has no profile slots. The reference for its cost is therefore the
switch-off image above, not the 1,709 / 2,690 of the profiled exact image.

| Combat Step/F | Reference | `SOR1-SAMP` | Change | Against the profiled exact image |
| --- | ---: | ---: | ---: | ---: |
| Default | 1665 | 1725 | +3.6% | 1709: +0.9% |
| Full | 2626 | 2781 | +5.9% | 2690: +3.4% |

The overhead in full mode, about 6%, is accepted at the 37-tick period.

- **Placement.** About 1 point of it is code placement. The handler moves
  every region by 144 bytes. The three windows taken without sampling run
  +0.0% to +0.6% in full mode and within 0.3% in default mode.
- **Per sample.** The rest is about 190 cycles a sample in full mode, about
  1.5 ticks for each of the 93 samples in a frame, and about 85 cycles in
  default mode.
- **The WAIT bucket costs nothing measurable.** Combat Step/F was 1726 /
  2785 without it (BIN `9b9f8b33…a16d`, runs `t7-samp2-*`) and is 1725 /
  2781 with it.

Two handler variants were built and run during development and rejected:

| Variant | BIN | Combat Step/F, default | Combat Step/F, full |
| --- | --- | ---: | ---: |
| Histogram and count through cached Low WRAM | `c2093f49…a77a4e1ee` | 1739 (+4.4%) | 2828 (+7.7%) |
| Handler fetched from its cache-through address (`sampler_isr \| 0x20000000` in the vector) | `6ae25828…c2a88f6c938c2c25fbf63aee58ffa4d` | not run | 2962 (+12.8%) |
| Kept: histogram cache-through, count in High WRAM | `9b9f8b33…381c1e750fa16d` (before WAIT) | 1726 (+3.7%) | 2785 (+6.1%) |

- **Cached Low WRAM is slower.** A cached Low WRAM read fills a whole line:
  HW-COST's `RD LO SEQ` measures 15.26 cycles per read in full mode. Going
  cache-through saved 43 ticks a frame.
- **Cache-through code is slower.** Fetching every handler instruction from
  the bus (`CODE HI CT`, 4.50 cycles per instruction) costs more than the
  cache lines the handler displaces.

### By class

The wait share is 43.7% of samples in default mode (27,276) and 13.5% in
full mode (8,278). The table gives each class's share of the samples taken
outside the wait (35,193 in default mode, 53,028 in full mode). The last
column is the ratio of full-mode to default-mode samples. The two runs take
almost the same number of samples, so that ratio is the ratio of time.

| Class | Default | Full | Full ÷ default |
| --- | ---: | ---: | ---: |
| region | 35.0% | 44.0% | 1.89 |
| interpreter | 11.7% | 10.6% | 1.37 |
| bus and VDP | 8.5% | 7.5% | 1.34 |
| video | 4.9% | 3.6% | 1.11 |
| sound | 2.6% | 2.2% | 1.24 |
| translated-code helpers | 23.4% | 20.9% | 1.35 |
| main | 8.7% | 6.5% | 1.12 |
| library | 4.4% | 3.3% | 1.13 |
| other | 0.5% | 1.2% | 3.39 |
| OTHER bucket | 0.27% | 0.15% | |
| all outside the wait | 100% | 100% | 1.51 |

- **Translated code dominates.** The regions and their out-of-line helpers
  take 58% (default) and 65% (full) of the time outside the wait. The
  helpers alone take 21–23%, about two thirds as much as the regions in
  default mode.
- **The largest helpers.** In default mode: `aot_movem_load` 2.6%,
  `aot_refresh_window` 2.3%, `aot_finish`, `aot_movem_store` and the
  `aot_r*`/`aot_w*` accessors.
- **Interpreter entry points.** The interpreter class includes the
  translated-code dispatcher `m68k_aot_run` (6.7% in default mode) and
  `m68k_run_inner` (2.3%).
- **Libgcc.** `__ashlsi3_r0` and `__lshrsi3_r0`, the variable-shift helpers,
  are most of the library class.
- **Full cache emulation hits the regions hardest.** Region time is 1.89
  times the default figure, against 1.11–1.37 for every other class.

### What still falls in "other"

These are the ten symbols with the most samples in the other class (counts
outside the wait, from the host mapping):

| Symbol | Default | Full |
| --- | ---: | ---: |
| `_peripheral_update` (SDK, SMPC pad handling) | 56 | 412 (0.8%) |
| `__dirent_walk.constprop.0` (SDK file list) | 63 | 86 |
| `_scu_wrap_6.lto_priv.0` (`scu_ihr_guard` wrapper) | 11 | 32 |
| `_scu_dma_config_set.constprop.0` | 6 | 21 |
| `_scu_wrap_10.lto_priv.0` | 11 | 16 |
| `_port_peripherals_free` | — | 15 |
| `___slave_polling_entry` | 10 | 14 |
| `_dbgio_init` | 6 | 11 |
| `__scu_dma_level0_handler.lto_priv.0` | — | 10 |
| `__slave_entry.lto_priv.0` | 6 | 10 |

None of them reaches 2% of the samples outside the wait.

- **`__dirent_walk` should not run during the route.** The code that runs is
  probably in an unnamed function placed just after it. Unknown.
- **`_peripheral_update` grows in full mode.** It is the peripheral
  handler's work at SMPC interrupt level 8, below the sampler's level 13.

### Regions

The 68000 blocks of each region come from
`./invenv.sh python -m tools.saturn.sample_map regions build/saturn-sor1-bench.63n9lV/aot_gen.c`.
The "% of regions" columns give each region's share of all region samples.

| Region | Blocks | 68000 entry range | Default | Full | Full ÷ default | % of regions, default | % of regions, full |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| R10 | 104 | `007EA8`–`010BB6` | 2989 | 5544 | 1.85 | 24.3 | 23.7 |
| R18 | 167 | `072950`–`073A62` | 1479 | 3242 | 2.19 | 12.0 | 13.9 |
| R19 | 82 | `0043AA`–`01955A` | 1415 | 2842 | 2.01 | 11.5 | 12.2 |
| R26 | 101 | `001802`–`0730B8` | 1307 | 2449 | 1.87 | 10.6 | 10.5 |
| R56 | 112 | `001C44`–`0120F4` | 613 | 1162 | 1.90 | 5.0 | 5.0 |
| R21 | 7 | `00B186`–`00B1DE` | 357 | 786 | 2.20 | 2.9 | 3.4 |
| R16 | 3 | `003B98`–`003BAC` | 471 | 503 | 1.07 | 3.8 | 2.2 |
| R23 | 3 | `004192`–`004224` | 253 | 502 | 1.98 | 2.1 | 2.1 |
| R89 | 68 | `000436`–`017FC8` | 283 | 496 | 1.75 | 2.3 | 2.1 |
| R13 | 51 | `00813C`–`0083DE` | 179 | 403 | 2.25 | 1.5 | 1.7 |
| R11 | 5 | `0103D0`–`010454` | 201 | 358 | 1.78 | 1.6 | 1.5 |
| R32 | 5 | `0068BA`–`00B17E` | 141 | 310 | 2.20 | 1.1 | 1.3 |
| R3 | 4 | `00807A`–`00808A` | 219 | 214 | 0.98 | 1.8 | 0.9 |

- **R10, R18, R19 and R26 lead in both modes.** Together they hold 58% of
  the region samples in default mode and 60% in full mode.
- **R13, R18, R21 and R32 grow the most in full mode.** Each takes 2.2 times
  its default-mode time, against 1.89 for the regions as a whole. R18's share
  of the region samples rises the most, from 12.0% to 13.9%.
- **R16 and R3 differ most between the modes.** Their time hardly changes (×1.07
  and ×0.98), so their share of the region samples falls by about half. They
  are loops of three and four blocks. Hypothesis: they fit in the cache, so
  full cache emulation adds almost nothing to them.

## Interpretation

Evidence: Saturn emulator (Mednafen 1.32.1), one run per image and mode.

- **The profiler works and does not change the emulation.** The work RAM
  digest, the instruction count and all 258 checks match in both modes and
  in transfer timing. Every sample is counted, and the screen's totals equal
  the host's totals from the exit state. Confirmed (Saturn emulator).
- **Most of the time outside the wait is translated code: 58% in default
  mode, 65% in full mode.** A third (full) to two fifths (default) of that is
  out-of-line helpers rather than region bodies. Confirmed for this image in Mednafen.
- **Full cache emulation hits the region bodies hardest.** They take 1.9 times
  their default-mode time, against 1.1–1.4 for the rest. Some regions grow by
  2.2 times and small loops hardly at all. Confirmed for this image in
  Mednafen. Whether the console shows the same pattern is a Hypothesis, to be
  tested region by region on the console card.
- **The sampler costs 3.6% (default) and 5.9% (full) of combat Step/F.** The
  console may pay a cost closer to full mode's, since full mode predicted the
  console within about 2%. Hypothesis.
- **Region shares describe the sampled image.** It is slower than the
  unsampled image and its code sits 144 bytes later. Its region shares are
  close to the unsampled image's but not the same.
